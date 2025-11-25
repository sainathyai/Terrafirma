#include "web_server.h"
#include "../core/application.h"

#ifdef _WIN32
    #include <winsock2.h>
    #include <ws2tcpip.h>
    #pragma comment(lib, "ws2_32.lib")
    #define CLOSE_SOCKET closesocket
    typedef int socklen_t;
#else
    #include <sys/socket.h>
    #include <netinet/in.h>
    #include <unistd.h>
    #include <arpa/inet.h>
    #define CLOSE_SOCKET close
    #define SOCKET int
    #define INVALID_SOCKET -1
#endif

#include <sstream>
#include <iostream>
#include <fstream>
#include <cstring>
#include <ctime>

WebServer::WebServer(int port, Application* app)
    : port_(port), app_(app), serverSocket_(INVALID_SOCKET), running_(false),
      frameWidth_(1280), frameHeight_(720) {
#ifdef _WIN32
    WSADATA wsaData;
    WSAStartup(MAKEWORD(2, 2), &wsaData);
#endif
}

WebServer::~WebServer() {
    stop();
#ifdef _WIN32
    WSACleanup();
#endif
}

bool WebServer::start() {
    if (running_) return true;
    
    serverSocket_ = socket(AF_INET, SOCK_STREAM, 0);
    if (serverSocket_ == INVALID_SOCKET) {
        std::cerr << "Failed to create socket on port " << port_ << std::endl;
        return false;
    }
    
    int opt = 1;
    setsockopt(serverSocket_, SOL_SOCKET, SO_REUSEADDR, (const char*)&opt, sizeof(opt));
    
    struct sockaddr_in serverAddr;
    memset(&serverAddr, 0, sizeof(serverAddr));
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_addr.s_addr = INADDR_ANY;
    serverAddr.sin_port = htons(port_);
    
    if (bind(serverSocket_, (struct sockaddr*)&serverAddr, sizeof(serverAddr)) < 0) {
        std::cerr << "Failed to bind to port " << port_ << std::endl;
        CLOSE_SOCKET(serverSocket_);
        return false;
    }
    
    if (listen(serverSocket_, 10) < 0) {
        std::cerr << "Failed to listen on port " << port_ << std::endl;
        CLOSE_SOCKET(serverSocket_);
        return false;
    }
    
    running_ = true;
    serverThread_ = std::thread(&WebServer::serverLoop, this);
    std::cout << "Web server started on port " << port_ << std::endl;
    return true;
}

void WebServer::stop() {
    running_ = false;
    if (serverSocket_ != INVALID_SOCKET) {
        CLOSE_SOCKET(serverSocket_);
        serverSocket_ = INVALID_SOCKET;
    }
    if (serverThread_.joinable()) {
        serverThread_.join();
    }
}

void WebServer::updateFrame(const std::vector<uint8_t>& frameData, int width, int height) {
    std::lock_guard<std::mutex> lock(frameMutex_);
    frameBuffer_ = frameData;
    frameWidth_ = width;
    frameHeight_ = height;
}

void WebServer::serverLoop() {
    while (running_) {
        struct sockaddr_in clientAddr;
        socklen_t clientLen = sizeof(clientAddr);
        
        int clientSocket = accept(serverSocket_, (struct sockaddr*)&clientAddr, &clientLen);
        if (clientSocket < 0) {
            if (running_) continue;
            break;
        }
        
        char buffer[4096];
        int bytesRead = recv(clientSocket, buffer, sizeof(buffer) - 1, 0);
        if (bytesRead > 0) {
            buffer[bytesRead] = '\0';
            handleRequest(clientSocket, std::string(buffer));
        }
        
        CLOSE_SOCKET(clientSocket);
    }
}

void WebServer::handleRequest(int clientSocket, const std::string& request) {
    std::string path = "/";
    size_t pathStart = request.find("GET ");
    if (pathStart != std::string::npos) {
        pathStart += 4;
        size_t pathEnd = request.find(" ", pathStart);
        if (pathEnd != std::string::npos) {
            path = request.substr(pathStart, pathEnd - pathStart);
        }
    }
    
    size_t queryPos = path.find('?');
    if (queryPos != std::string::npos) {
        path = path.substr(0, queryPos);
    }
    
    std::string response;
    std::string contentType = "text/html";
    std::string body;
    
    if (path == "/" || path == "/index.html") {
        if (port_ == 8080) {
            body = getHTMLPage();
        } else if (port_ == 8081) {
            body = getWebGLPage();
        } else {
            body = getThreeJSPage();
        }
    } else if (path == "/frame.jpg") {
        std::lock_guard<std::mutex> lock(frameMutex_);
        contentType = "application/octet-stream";
        body = std::string(frameBuffer_.begin(), frameBuffer_.end());
        
        response = "HTTP/1.1 200 OK\r\n";
        response += "Content-Type: " + contentType + "\r\n";
        response += "X-Width: " + std::to_string(frameWidth_) + "\r\n";
        response += "X-Height: " + std::to_string(frameHeight_) + "\r\n";
        response += "Content-Length: " + std::to_string(body.size()) + "\r\n\r\n";
        response += body;
        send(clientSocket, response.c_str(), response.size(), 0);
        return;
    } else if (path == "/api/roverData") {
        contentType = "application/json";
        if (app_) {
            std::ostringstream json;
            json << "{\"rovers\":{";
            auto states = app_->getAllRoverStates();
            bool first = true;
            for (const auto& state : states) {
                if (state.isValid) {
                    if (!first) json << ",";
                    json << "\"" << state.roverID << "\":{";
                    json << "\"valid\":true,";
                    json << "\"position\":{\"x\":" << state.position.x 
                         << ",\"y\":" << state.position.y 
                         << ",\"z\":" << state.position.z << "},";
                    json << "\"rotation\":{\"x\":" << state.rotation.x 
                         << ",\"y\":" << state.rotation.y 
                         << ",\"z\":" << state.rotation.z << "},";
                    json << "\"buttonStates\":" << (int)state.buttonStates;
                    json << "}";
                    first = false;
                }
            }
            json << "},\"pointClouds\":{";
            
            // Add point cloud data
            auto pointClouds = app_->getAllPointClouds();
            bool firstCloud = true;
            for (const auto& [roverId, points] : pointClouds) {
                if (!firstCloud) json << ",";
                json << "\"" << roverId << "\":[";
                bool firstPt = true;
                // Limit to 10000 points per rover for performance
                int count = 0;
                for (const auto& p : points) {
                    if (count++ >= 10000) break;
                    if (!firstPt) json << ",";
                    json << "[" << p.x << "," << p.y << "," << p.z << "]";
                    firstPt = false;
                }
                json << "]";
                firstCloud = false;
            }
            
            json << "},\"terrain\":{\"vertices\":[";
            
            // Add terrain mesh data
            std::vector<glm::vec3> vertices;
            std::vector<glm::uvec3> triangles;
            app_->getTerrainMesh(vertices, triangles);
            
            // Limit vertices for performance
            int maxVerts = std::min((int)vertices.size(), 20000);
            for (int i = 0; i < maxVerts; i++) {
                if (i > 0) json << ",";
                json << "[" << vertices[i].x << "," << vertices[i].y << "," << vertices[i].z << "]";
            }
            json << "],\"triangles\":[";
            
            // Only include triangles that reference valid vertices
            bool firstTri = true;
            for (const auto& t : triangles) {
                if (t.x < (unsigned)maxVerts && t.y < (unsigned)maxVerts && t.z < (unsigned)maxVerts) {
                    if (!firstTri) json << ",";
                    json << "[" << t.x << "," << t.y << "," << t.z << "]";
                    firstTri = false;
                }
            }
            json << "]}}";
            body = json.str();
        } else {
            body = "{\"rovers\":{},\"pointClouds\":{},\"terrain\":{\"vertices\":[],\"triangles\":[]}}";
        }
    } else if (path == "/api/status") {
        contentType = "application/json";
        body = "{\"selectedRover\":1,\"followMode\":false,\"wireframe\":false}";
    } else {
        response = "HTTP/1.1 404 Not Found\r\n\r\n";
        send(clientSocket, response.c_str(), response.size(), 0);
        return;
    }
    
    response = "HTTP/1.1 200 OK\r\n";
    response += "Content-Type: " + contentType + "\r\n";
    response += "Access-Control-Allow-Origin: *\r\n";
    response += "Content-Length: " + std::to_string(body.size()) + "\r\n\r\n";
    response += body;
    send(clientSocket, response.c_str(), response.size(), 0);
}

std::string WebServer::getHTMLPage() {
    return R"HTML(<!DOCTYPE html>
<html><head><title>Rover Visualizer</title>
<style>
*{margin:0;padding:0;box-sizing:border-box}
body{background:#1a1a2e;overflow:hidden;font-family:-apple-system,BlinkMacSystemFont,'Segoe UI',Roboto,sans-serif}
#control-panel{position:fixed;top:10px;right:10px;background:rgba(20,20,30,0.95);border-radius:10px;color:#e0e0e0;min-width:260px;z-index:1000;box-shadow:0 4px 20px rgba(0,0,0,0.5);transition:all 0.3s}
#control-panel.minimized .panel-content{display:none}
#control-panel.minimized{min-width:auto}
.panel-header{display:flex;justify-content:space-between;align-items:center;padding:12px 15px;border-bottom:1px solid #333;cursor:pointer}
.panel-title{font-weight:600;font-size:14px}
.minimize-btn{background:none;border:none;color:#888;font-size:18px;cursor:pointer;padding:0 5px}
.minimize-btn:hover{color:#fff}
.panel-content{padding:12px 15px}
.section{margin-bottom:12px;padding-bottom:10px;border-bottom:1px solid #2a2a3a}
.section:last-child{border-bottom:none;margin-bottom:0}
.section-title{font-size:11px;color:#888;text-transform:uppercase;margin-bottom:8px;letter-spacing:0.5px}
.rover-btn{background:#2a2a3a;border:1px solid #3a3a4a;color:#ccc;padding:6px 12px;margin:2px;cursor:pointer;border-radius:5px;font-size:12px;transition:all 0.2s}
.rover-btn:hover{background:#3a3a4a;border-color:#4a4a5a}
.rover-btn.active{background:#4a7c59;border-color:#5a9c69;color:#fff}
.cmd-btn{background:#2a2a3a;border:1px solid #3a3a4a;color:#ccc;padding:5px 10px;margin:2px;cursor:pointer;border-radius:4px;font-size:11px}
.cmd-btn.on{background:#4a7c59;border-color:#5a9c69;color:#fff}
.cmd-btn:hover{background:#3a3a4a}
.info-row{display:flex;justify-content:space-between;font-size:12px;margin:3px 0}
.info-label{color:#888}
.info-value{color:#4a9}
.status-dot{display:inline-block;width:8px;height:8px;border-radius:50%;margin-right:6px}
.status-dot.connected{background:#4a9}
.status-dot.disconnected{background:#a44}
.toggle-btn{background:#2a2a3a;border:1px solid #3a3a4a;color:#ccc;padding:5px 10px;margin:2px;cursor:pointer;border-radius:4px;font-size:11px}
.toggle-btn.active{background:#4a7c59;color:#fff}
.shortcuts{font-size:10px;color:#666;line-height:1.6}
</style>
<script src="https://cdnjs.cloudflare.com/ajax/libs/three.js/r128/three.min.js"></script>
<script src="https://cdn.jsdelivr.net/npm/three@0.128.0/examples/js/controls/OrbitControls.js"></script>
</head><body>
<div id="control-panel">
<div class="panel-header" onclick="togglePanel()">
<span class="panel-title">Rover Visualizer</span>
<button class="minimize-btn" id="minBtn">−</button>
</div>
<div class="panel-content">
<div class="section">
<div style="margin-bottom:8px"><span class="status-dot" id="statusDot"></span><span id="connectionStatus">Connecting...</span></div>
<div class="info-row"><span class="info-label">Rovers:</span><span class="info-value" id="roverCount">0</span></div>
</div>
<div class="section">
<div class="section-title">Select Rover</div>
<div id="roverButtons"></div>
</div>
<div class="section" id="roverInfoSection" style="display:none">
<div class="section-title">Rover <span id="selectedRoverId">1</span> Status</div>
<div class="info-row"><span class="info-label">Position X:</span><span class="info-value" id="posX">-</span></div>
<div class="info-row"><span class="info-label">Position Y:</span><span class="info-value" id="posY">-</span></div>
<div class="info-row"><span class="info-label">Position Z:</span><span class="info-value" id="posZ">-</span></div>
<div class="info-row"><span class="info-label">Heading:</span><span class="info-value" id="heading">-</span></div>
</div>
<div class="section">
<div class="section-title">Commands</div>
<div id="cmdButtons"></div>
</div>
<div class="section">
<div class="section-title">View Options</div>
<button class="toggle-btn" id="followBtn" onclick="toggleFollow()">Follow Mode</button>
<button class="toggle-btn" id="gridBtn" onclick="toggleGrid()">Grid</button>
</div>
<div class="section">
<div class="section-title">Keyboard Shortcuts</div>
<div class="shortcuts">1-5: Select rover | F: Toggle follow<br>R: Reset camera | G: Toggle grid</div>
</div>
</div>
</div>
<script>
var selectedRover=1,followMode=false,showGrid=true,roverData={},commandStates={};
var scene,camera,renderer,controls,grid,rovers={},roverColors=[0x22cc66,0xff7744,0x4488ff,0xcc44ff,0xffcc22];

function init(){
scene=new THREE.Scene();scene.background=new THREE.Color(0x1a1a2e);
camera=new THREE.PerspectiveCamera(60,window.innerWidth/window.innerHeight,1,10000);
camera.position.set(300,200,300);
renderer=new THREE.WebGLRenderer({antialias:true});
renderer.setSize(window.innerWidth,window.innerHeight);
renderer.setPixelRatio(Math.min(window.devicePixelRatio,2));
document.body.insertBefore(renderer.domElement,document.body.firstChild);
controls=new THREE.OrbitControls(camera,renderer.domElement);
controls.enableDamping=true;controls.dampingFactor=0.08;controls.target.set(200,0,200);
grid=new THREE.GridHelper(2000,100,0x334455,0x222233);scene.add(grid);
scene.add(new THREE.AmbientLight(0x666666));
var sun=new THREE.DirectionalLight(0xffffff,0.7);sun.position.set(200,400,200);scene.add(sun);
animate();
}

function createRover(id){
var g=new THREE.Group();var c=roverColors[(parseInt(id)-1)%5];
var body=new THREE.Mesh(new THREE.BoxGeometry(5,2.5,4),new THREE.MeshPhongMaterial({color:c}));
body.position.y=1.25;g.add(body);
var nose=new THREE.Mesh(new THREE.ConeGeometry(0.6,2,8),new THREE.MeshPhongMaterial({color:0xffffff}));
nose.rotation.x=-Math.PI/2;nose.position.set(0,1.25,2.5);g.add(nose);
scene.add(g);return g;
}

function updateRover(id,data){
if(!rovers[id])rovers[id]=createRover(id);
rovers[id].position.set(data.position.x,data.position.y,data.position.z);
if(data.rotation)rovers[id].rotation.y=-data.rotation.y*Math.PI/180;
}

function selectRover(id){
selectedRover=id;
document.querySelectorAll('.rover-btn').forEach(b=>b.classList.remove('active'));
var btn=document.getElementById('rover-btn-'+id);if(btn)btn.classList.add('active');
document.getElementById('selectedRoverId').textContent=id;
updateCmdButtons();
if(!followMode&&roverData[id]&&roverData[id].valid){
controls.target.set(roverData[id].position.x,0,roverData[id].position.z);
}
}

function toggleFollow(){
followMode=!followMode;
document.getElementById('followBtn').classList.toggle('active',followMode);
controls.enabled=!followMode;
}

function toggleGrid(){
showGrid=!showGrid;grid.visible=showGrid;
document.getElementById('gridBtn').classList.toggle('active',showGrid);
}

function togglePanel(){
document.getElementById('control-panel').classList.toggle('minimized');
document.getElementById('minBtn').textContent=document.getElementById('control-panel').classList.contains('minimized')?'+':'−';
}

function sendCommand(roverId,cmdId){
var key=roverId+'_'+cmdId;
commandStates[key]=!commandStates[key];
updateCmdButtons();
fetch('/api/command?rover='+roverId+'&cmd='+cmdId+'&state='+(commandStates[key]?1:0)).catch(()=>{});
}

function updateCmdButtons(){
var html='';
for(var i=0;i<4;i++){
var key=selectedRover+'_'+i;
var on=commandStates[key]||false;
html+='<button class="cmd-btn'+(on?' on':'')+'" onclick="sendCommand('+selectedRover+','+i+')">CMD'+(i+1)+(on?' ON':' OFF')+'</button>';
}
document.getElementById('cmdButtons').innerHTML=html;
}

function pollData(){
fetch('/api/roverData').then(r=>r.json()).then(data=>{
roverData=data.rovers||{};
var keys=Object.keys(roverData);
document.getElementById('roverCount').textContent=keys.length;
document.getElementById('connectionStatus').textContent='Connected';
document.getElementById('statusDot').className='status-dot connected';

var btns=document.getElementById('roverButtons');btns.innerHTML='';
keys.forEach(id=>{
var btn=document.createElement('button');
btn.className='rover-btn'+(parseInt(id)==selectedRover?' active':'');
btn.id='rover-btn-'+id;btn.textContent='R'+id;
btn.onclick=()=>selectRover(parseInt(id));
btns.appendChild(btn);
if(roverData[id].valid)updateRover(id,roverData[id]);
});

var r=roverData[selectedRover];
if(r&&r.valid){
document.getElementById('roverInfoSection').style.display='block';
document.getElementById('posX').textContent=r.position.x.toFixed(1);
document.getElementById('posY').textContent=r.position.y.toFixed(1);
document.getElementById('posZ').textContent=r.position.z.toFixed(1);
document.getElementById('heading').textContent=(r.rotation?r.rotation.y.toFixed(1):'0')+'°';

if(followMode&&rovers[selectedRover]){
var pos=rovers[selectedRover].position;
camera.position.set(pos.x-50,pos.y+30,pos.z-50);
camera.lookAt(pos);
}
}
}).catch(()=>{
document.getElementById('connectionStatus').textContent='Disconnected';
document.getElementById('statusDot').className='status-dot disconnected';
});
}

function animate(){
requestAnimationFrame(animate);
if(!followMode)controls.update();
renderer.render(scene,camera);
}

document.addEventListener('keydown',e=>{
if(e.key>='1'&&e.key<='5')selectRover(parseInt(e.key));
else if(e.key.toLowerCase()=='f')toggleFollow();
else if(e.key.toLowerCase()=='r'){camera.position.set(300,200,300);controls.target.set(200,0,200);}
else if(e.key.toLowerCase()=='g')toggleGrid();
else if(e.key=='Escape'&&followMode)toggleFollow();
});

window.addEventListener('resize',()=>{
camera.aspect=window.innerWidth/window.innerHeight;
camera.updateProjectionMatrix();
renderer.setSize(window.innerWidth,window.innerHeight);
});

init();
setInterval(pollData,150);
updateCmdButtons();
document.getElementById('gridBtn').classList.add('active');
</script></body></html>)HTML";
}

std::string WebServer::getWebGLPage() {
    return R"HTML(<!DOCTYPE html>
<html><head><meta charset="UTF-8"><title>Rover Visualizer - WebGL</title>
<style>
*{margin:0;padding:0;box-sizing:border-box}
body{background:#0a0a12;overflow:hidden;font-family:'Segoe UI',system-ui,sans-serif}
canvas{display:block}
#control-panel{position:fixed;top:15px;right:15px;background:linear-gradient(135deg,rgba(20,20,35,0.95),rgba(15,15,25,0.98));border-radius:12px;color:#e0e0e0;min-width:280px;z-index:1000;box-shadow:0 8px 32px rgba(0,0,0,0.6),inset 0 1px 0 rgba(255,255,255,0.05);border:1px solid rgba(255,255,255,0.08)}
#control-panel.minimized .panel-content{display:none}
.panel-header{display:flex;justify-content:space-between;align-items:center;padding:14px 18px;border-bottom:1px solid rgba(255,255,255,0.08);cursor:pointer}
.panel-title{font-weight:600;font-size:15px;background:linear-gradient(90deg,#4af,#8cf);-webkit-background-clip:text;-webkit-text-fill-color:transparent}
.minimize-btn{background:none;border:none;color:#666;font-size:20px;cursor:pointer;transition:color 0.2s}
.minimize-btn:hover{color:#fff}
.panel-content{padding:15px 18px}
.section{margin-bottom:14px;padding-bottom:12px;border-bottom:1px solid rgba(255,255,255,0.05)}
.section:last-child{border-bottom:none;margin-bottom:0}
.section-title{font-size:10px;color:#668;text-transform:uppercase;margin-bottom:10px;letter-spacing:1px;font-weight:600}
.rover-btn{background:rgba(40,40,60,0.8);border:1px solid rgba(80,80,120,0.3);color:#aab;padding:8px 14px;margin:3px;cursor:pointer;border-radius:6px;font-size:12px;transition:all 0.2s;font-weight:500}
.rover-btn:hover{background:rgba(60,60,90,0.9);border-color:rgba(100,100,150,0.5);transform:translateY(-1px)}
.rover-btn.active{background:linear-gradient(135deg,#2a6,#3b8);border-color:#4c9;color:#fff;box-shadow:0 2px 12px rgba(50,180,100,0.3)}
.cmd-btn{background:rgba(40,40,60,0.6);border:1px solid rgba(80,80,120,0.3);color:#99a;padding:6px 12px;margin:3px;cursor:pointer;border-radius:5px;font-size:11px;transition:all 0.15s}
.cmd-btn:hover{background:rgba(60,60,90,0.8)}
.cmd-btn.on{background:linear-gradient(135deg,#c62,#e84);border-color:#f95;color:#fff}
.info-row{display:flex;justify-content:space-between;font-size:12px;margin:4px 0;padding:2px 0}
.info-label{color:#668}
.info-value{color:#4cf;font-family:'Consolas',monospace;font-weight:500}
.status-dot{display:inline-block;width:8px;height:8px;border-radius:50%;margin-right:8px;box-shadow:0 0 8px currentColor}
.status-dot.connected{background:#4c8;color:#4c8}
.status-dot.disconnected{background:#c44;color:#c44}
.toggle-btn{background:rgba(40,40,60,0.6);border:1px solid rgba(80,80,120,0.3);color:#99a;padding:6px 12px;margin:3px;cursor:pointer;border-radius:5px;font-size:11px;transition:all 0.15s}
.toggle-btn:hover{background:rgba(60,60,90,0.8)}
.toggle-btn.active{background:linear-gradient(135deg,#38a,#4ad);border-color:#5be;color:#fff}
.shortcuts{font-size:10px;color:#557;line-height:1.8}
</style></head><body>
<canvas id="glCanvas"></canvas>
<div id="control-panel">
<div class="panel-header" onclick="togglePanel()">
<span class="panel-title">WebGL Rover Viewer</span>
<button class="minimize-btn" id="minBtn">-</button>
</div>
<div class="panel-content">
<div class="section">
<div style="margin-bottom:10px"><span class="status-dot" id="statusDot"></span><span id="connectionStatus">Connecting...</span></div>
<div class="info-row"><span class="info-label">Rovers:</span><span class="info-value" id="roverCount">0</span></div>
<div class="info-row"><span class="info-label">Points:</span><span class="info-value" id="pointCount">0</span></div>
</div>
<div class="section">
<div class="section-title">Select Rover</div>
<div id="roverButtons"></div>
</div>
<div class="section" id="roverInfoSection" style="display:none">
<div class="section-title">Rover <span id="selectedRoverId">1</span></div>
<div class="info-row"><span class="info-label">X:</span><span class="info-value" id="posX">-</span></div>
<div class="info-row"><span class="info-label">Y:</span><span class="info-value" id="posY">-</span></div>
<div class="info-row"><span class="info-label">Z:</span><span class="info-value" id="posZ">-</span></div>
<div class="info-row"><span class="info-label">Heading:</span><span class="info-value" id="heading">-</span></div>
</div>
<div class="section">
<div class="section-title">Commands</div>
<div id="cmdButtons"></div>
</div>
<div class="section">
<div class="section-title">Display</div>
<button class="toggle-btn" id="followBtn" onclick="toggleFollow()">Follow</button>
<button class="toggle-btn active" id="gridBtn" onclick="toggleGrid()">Grid</button>
<button class="toggle-btn active" id="pointsBtn" onclick="togglePoints()">Points</button>
<button class="toggle-btn active" id="terrainBtn" onclick="toggleTerrain()">Terrain</button>
</div>
<div class="section">
<div class="section-title">Controls</div>
<div class="shortcuts">Left-drag: Orbit | Right-drag: Pan | Scroll: Zoom<br>1-5: Rover | F: Follow | R: Reset | G: Grid<br>P: Points | T: Terrain</div>
</div>
</div>
</div>
<script>
var canvas=document.getElementById('glCanvas');
canvas.width=window.innerWidth;canvas.height=window.innerHeight;
var gl=canvas.getContext('webgl2')||canvas.getContext('webgl');
if(!gl){alert('WebGL not supported');throw new Error('No WebGL');}

var selectedRover=1,followMode=false,showGrid=true,showPoints=true,showTerrain=true;
var roverData={},pointCloudData={},terrainData={vertices:[],triangles:[]},commandStates={};
var camTarget={x:200,y:0,z:200},camYaw=-0.785,camPitch=-0.5,camDist=300;
var lastTerrainUpdate=0,terrainUpdateInterval=3000;
var dragMode=0,lastX=0,lastY=0;
var roverColors=[[0.2,0.9,0.5],[1,0.5,0.3],[0.3,0.6,1],[0.9,0.3,1],[1,0.85,0.2]];

var vsSource='attribute vec3 aPos;attribute vec3 aColor;uniform mat4 uMVP;varying vec3 vColor;void main(){gl_Position=uMVP*vec4(aPos,1.0);vColor=aColor;gl_PointSize=2.5;}';
var fsSource='precision mediump float;varying vec3 vColor;void main(){gl_FragColor=vec4(vColor,1.0);}';

function createShader(t,s){var sh=gl.createShader(t);gl.shaderSource(sh,s);gl.compileShader(sh);return sh;}
var prog=gl.createProgram();
gl.attachShader(prog,createShader(gl.VERTEX_SHADER,vsSource));
gl.attachShader(prog,createShader(gl.FRAGMENT_SHADER,fsSource));
gl.linkProgram(prog);
var aPos=gl.getAttribLocation(prog,'aPos'),aColor=gl.getAttribLocation(prog,'aColor'),uMVP=gl.getUniformLocation(prog,'uMVP');

var gridVerts=[];
for(var i=-500;i<=500;i+=25){var c=i===0?0.35:0.15;
gridVerts.push(i,0,-500,c,c*1.1,c*1.3,i,0,500,c,c*1.1,c*1.3);
gridVerts.push(-500,0,i,c,c*1.1,c*1.3,500,0,i,c,c*1.1,c*1.3);}
var gridBuf=gl.createBuffer();gl.bindBuffer(gl.ARRAY_BUFFER,gridBuf);
gl.bufferData(gl.ARRAY_BUFFER,new Float32Array(gridVerts),gl.STATIC_DRAW);
var gridCount=gridVerts.length/6;

var pointBuf=gl.createBuffer(),pointCount=0;
var terrainBuf=gl.createBuffer(),terrainCount=0;

function updatePointCloudBuffer(){
var verts=[];
Object.keys(pointCloudData).forEach(function(id){
var pts=pointCloudData[id];if(!pts)return;
var c=roverColors[(parseInt(id)-1)%5];
pts.forEach(function(p){verts.push(p[0],p[1],p[2],c[0]*0.7,c[1]*0.7,c[2]*0.7);});});
pointCount=verts.length/6;
if(pointCount>0){gl.bindBuffer(gl.ARRAY_BUFFER,pointBuf);gl.bufferData(gl.ARRAY_BUFFER,new Float32Array(verts),gl.DYNAMIC_DRAW);}
document.getElementById('pointCount').textContent=pointCount.toLocaleString();}

function updateTerrainBuffer(){
var now=Date.now();
if(now-lastTerrainUpdate<terrainUpdateInterval)return;
lastTerrainUpdate=now;
if(!terrainData.vertices||terrainData.vertices.length===0){terrainCount=0;return;}
var verts=[];
terrainData.triangles.forEach(function(tri){
for(var i=0;i<3;i++){var v=terrainData.vertices[tri[i]];
if(v){var h=Math.max(0,Math.min(1,(v[1]+10)/40));
verts.push(v[0],v[1],v[2],0.2+h*0.3,0.4+h*0.2,0.3+h*0.1);}}});
terrainCount=verts.length/6;
if(terrainCount>0){gl.bindBuffer(gl.ARRAY_BUFFER,terrainBuf);gl.bufferData(gl.ARRAY_BUFFER,new Float32Array(verts),gl.DYNAMIC_DRAW);}}

function createRoverMesh(c,heading){
var v=[],sz=5,h=2.5,d=4;
var cos=Math.cos(-heading*Math.PI/180),sin=Math.sin(-heading*Math.PI/180);
function rot(x,z){return[x*cos-z*sin,z*cos+x*sin];}
var corners=[[-sz/2,-d/2],[sz/2,-d/2],[sz/2,d/2],[-sz/2,d/2]];
corners=corners.map(function(p){return rot(p[0],p[1]);});
v.push(corners[0][0],0,corners[0][1],c[0]*0.7,c[1]*0.7,c[2]*0.7);
v.push(corners[1][0],0,corners[1][1],c[0]*0.7,c[1]*0.7,c[2]*0.7);
v.push(corners[2][0],0,corners[2][1],c[0]*0.7,c[1]*0.7,c[2]*0.7);
v.push(corners[0][0],0,corners[0][1],c[0]*0.7,c[1]*0.7,c[2]*0.7);
v.push(corners[2][0],0,corners[2][1],c[0]*0.7,c[1]*0.7,c[2]*0.7);
v.push(corners[3][0],0,corners[3][1],c[0]*0.7,c[1]*0.7,c[2]*0.7);
v.push(corners[0][0],h,corners[0][1],c[0],c[1],c[2]);
v.push(corners[2][0],h,corners[2][1],c[0],c[1],c[2]);
v.push(corners[1][0],h,corners[1][1],c[0],c[1],c[2]);
v.push(corners[0][0],h,corners[0][1],c[0],c[1],c[2]);
v.push(corners[3][0],h,corners[3][1],c[0],c[1],c[2]);
v.push(corners[2][0],h,corners[2][1],c[0],c[1],c[2]);
for(var i=0;i<4;i++){var j=(i+1)%4;
v.push(corners[i][0],0,corners[i][1],c[0]*0.85,c[1]*0.85,c[2]*0.85);
v.push(corners[j][0],0,corners[j][1],c[0]*0.85,c[1]*0.85,c[2]*0.85);
v.push(corners[j][0],h,corners[j][1],c[0]*0.85,c[1]*0.85,c[2]*0.85);
v.push(corners[i][0],0,corners[i][1],c[0]*0.85,c[1]*0.85,c[2]*0.85);
v.push(corners[j][0],h,corners[j][1],c[0]*0.85,c[1]*0.85,c[2]*0.85);
v.push(corners[i][0],h,corners[i][1],c[0]*0.85,c[1]*0.85,c[2]*0.85);}
var front=rot(0,d/2+1.5);var fl=rot(-0.8,d/2),fr=rot(0.8,d/2);
v.push(front[0],h/2,front[1],1,1,1);v.push(fl[0],h/2-0.5,fl[1],0.8,0.8,0.8);v.push(fr[0],h/2-0.5,fr[1],0.8,0.8,0.8);
v.push(front[0],h/2,front[1],1,1,1);v.push(fr[0],h/2+0.5,fr[1],0.8,0.8,0.8);v.push(fl[0],h/2+0.5,fl[1],0.8,0.8,0.8);
return new Float32Array(v);}

function mat4Mult(a,b){var r=new Float32Array(16);for(var i=0;i<4;i++)for(var j=0;j<4;j++){r[i*4+j]=0;for(var k=0;k<4;k++)r[i*4+j]+=a[i*4+k]*b[k*4+j];}return r;}
function mat4Persp(fov,asp,n,f){var t=Math.tan(fov/2),r=new Float32Array(16);r[0]=1/(asp*t);r[5]=1/t;r[10]=-(f+n)/(f-n);r[11]=-1;r[14]=-2*f*n/(f-n);return r;}
function mat4LookAt(ex,ey,ez,tx,ty,tz){
var fx=tx-ex,fy=ty-ey,fz=tz-ez;var fl=Math.sqrt(fx*fx+fy*fy+fz*fz);if(fl>0){fx/=fl;fy/=fl;fz/=fl;}
var ux=0,uy=1,uz=0;var sx=fy*uz-fz*uy,sy=fz*ux-fx*uz,sz=fx*uy-fy*ux;
var sl=Math.sqrt(sx*sx+sy*sy+sz*sz);if(sl>0){sx/=sl;sy/=sl;sz/=sl;}
var ux2=sy*fz-sz*fy,uy2=sz*fx-sx*fz,uz2=sx*fy-sy*fx;
return new Float32Array([sx,ux2,-fx,0,sy,uy2,-fy,0,sz,uz2,-fz,0,-(sx*ex+sy*ey+sz*ez),-(ux2*ex+uy2*ey+uz2*ez),fx*ex+fy*ey+fz*ez,1]);}
function mat4Trans(x,y,z){var r=new Float32Array(16);r[0]=r[5]=r[10]=r[15]=1;r[12]=x;r[13]=y;r[14]=z;return r;}

canvas.oncontextmenu=function(e){e.preventDefault();};
canvas.onmousedown=function(e){dragMode=e.button===0?1:(e.button===2?2:0);lastX=e.clientX;lastY=e.clientY;e.preventDefault();};
canvas.onmouseup=function(){dragMode=0;};
canvas.onmouseleave=function(){dragMode=0;};
canvas.onmousemove=function(e){
if(followMode||dragMode===0)return;var dx=e.clientX-lastX,dy=e.clientY-lastY;
if(dragMode===1){camYaw+=dx*0.005;camPitch=Math.max(-1.55,Math.min(-0.05,camPitch+dy*0.005));}
else if(dragMode===2){var panSpeed=camDist*0.002;
var right={x:Math.cos(camYaw),z:-Math.sin(camYaw)};var fwd={x:Math.sin(camYaw),z:Math.cos(camYaw)};
camTarget.x-=right.x*dx*panSpeed+fwd.x*dy*panSpeed;camTarget.z-=right.z*dx*panSpeed+fwd.z*dy*panSpeed;}
lastX=e.clientX;lastY=e.clientY;};
canvas.onwheel=function(e){if(!followMode){camDist=Math.max(10,Math.min(5000,camDist*Math.pow(1.001,e.deltaY)));}e.preventDefault();};

function getCamPos(){var cp=Math.cos(camPitch),sp=Math.sin(camPitch),cy=Math.cos(camYaw),sy=Math.sin(camYaw);
return{x:camTarget.x+camDist*cp*sy,y:camTarget.y-camDist*sp,z:camTarget.z+camDist*cp*cy};}

gl.clearColor(0.04,0.04,0.07,1);gl.enable(gl.DEPTH_TEST);

var roverBufs={};
function render(){
gl.clear(gl.COLOR_BUFFER_BIT|gl.DEPTH_BUFFER_BIT);
var cam=getCamPos(),asp=canvas.width/canvas.height;
if(followMode&&roverData[selectedRover]&&roverData[selectedRover].valid){
var p=roverData[selectedRover].position;var h=(roverData[selectedRover].rotation?roverData[selectedRover].rotation.y:0)*Math.PI/180;
cam={x:p.x-80*Math.sin(h),y:p.y+40,z:p.z-80*Math.cos(h)};camTarget={x:p.x,y:p.y,z:p.z};}
var proj=mat4Persp(1.0,asp,1,15000);var view=mat4LookAt(cam.x,cam.y,cam.z,camTarget.x,camTarget.y,camTarget.z);
var vp=mat4Mult(proj,view);gl.useProgram(prog);
if(showGrid){gl.uniformMatrix4fv(uMVP,false,vp);gl.bindBuffer(gl.ARRAY_BUFFER,gridBuf);
gl.vertexAttribPointer(aPos,3,gl.FLOAT,false,24,0);gl.enableVertexAttribArray(aPos);
gl.vertexAttribPointer(aColor,3,gl.FLOAT,false,24,12);gl.enableVertexAttribArray(aColor);gl.drawArrays(gl.LINES,0,gridCount);}
if(showTerrain&&terrainCount>0){gl.uniformMatrix4fv(uMVP,false,vp);gl.bindBuffer(gl.ARRAY_BUFFER,terrainBuf);
gl.vertexAttribPointer(aPos,3,gl.FLOAT,false,24,0);gl.enableVertexAttribArray(aPos);
gl.vertexAttribPointer(aColor,3,gl.FLOAT,false,24,12);gl.enableVertexAttribArray(aColor);gl.drawArrays(gl.TRIANGLES,0,terrainCount);}
if(showPoints&&pointCount>0){gl.uniformMatrix4fv(uMVP,false,vp);gl.bindBuffer(gl.ARRAY_BUFFER,pointBuf);
gl.vertexAttribPointer(aPos,3,gl.FLOAT,false,24,0);gl.enableVertexAttribArray(aPos);
gl.vertexAttribPointer(aColor,3,gl.FLOAT,false,24,12);gl.enableVertexAttribArray(aColor);gl.drawArrays(gl.POINTS,0,pointCount);}
Object.keys(roverData).forEach(function(id){var r=roverData[id];if(!r.valid)return;
var c=roverColors[(parseInt(id)-1)%5];var heading=r.rotation?r.rotation.y:0;
if(!roverBufs[id]||roverBufs[id].heading!==heading){var buf=gl.createBuffer();gl.bindBuffer(gl.ARRAY_BUFFER,buf);
gl.bufferData(gl.ARRAY_BUFFER,createRoverMesh(c,heading),gl.DYNAMIC_DRAW);roverBufs[id]={buf:buf,heading:heading,count:42};}
var mvp=mat4Mult(vp,mat4Trans(r.position.x,r.position.y,r.position.z));gl.uniformMatrix4fv(uMVP,false,mvp);
gl.bindBuffer(gl.ARRAY_BUFFER,roverBufs[id].buf);gl.vertexAttribPointer(aPos,3,gl.FLOAT,false,24,0);gl.enableVertexAttribArray(aPos);
gl.vertexAttribPointer(aColor,3,gl.FLOAT,false,24,12);gl.enableVertexAttribArray(aColor);gl.drawArrays(gl.TRIANGLES,0,roverBufs[id].count);});
requestAnimationFrame(render);}

function selectRover(id){selectedRover=id;document.querySelectorAll('.rover-btn').forEach(function(b){b.classList.remove('active');});
var btn=document.getElementById('rover-btn-'+id);if(btn)btn.classList.add('active');document.getElementById('selectedRoverId').textContent=id;updateCmdButtons();
if(!followMode&&roverData[id]&&roverData[id].valid){camTarget.x=roverData[id].position.x;camTarget.z=roverData[id].position.z;}}

function toggleFollow(){followMode=!followMode;document.getElementById('followBtn').classList.toggle('active',followMode);}
function toggleGrid(){showGrid=!showGrid;document.getElementById('gridBtn').classList.toggle('active',showGrid);}
function togglePoints(){showPoints=!showPoints;document.getElementById('pointsBtn').classList.toggle('active',showPoints);}
function toggleTerrain(){showTerrain=!showTerrain;document.getElementById('terrainBtn').classList.toggle('active',showTerrain);}
function togglePanel(){document.getElementById('control-panel').classList.toggle('minimized');document.getElementById('minBtn').textContent=document.getElementById('control-panel').classList.contains('minimized')?'+':'-';}

function sendCommand(roverId,cmdId){var key=roverId+'_'+cmdId;commandStates[key]=!commandStates[key];updateCmdButtons();fetch('/api/command?rover='+roverId+'&cmd='+cmdId+'&state='+(commandStates[key]?1:0)).catch(function(){});}

function updateCmdButtons(){var html='';for(var i=0;i<4;i++){var key=selectedRover+'_'+i;var on=commandStates[key]||false;
html+='<button class="cmd-btn'+(on?' on':'')+'" onclick="sendCommand('+selectedRover+','+i+')">CMD'+(i+1)+'</button>';}document.getElementById('cmdButtons').innerHTML=html;}

function pollData(){fetch('/api/roverData').then(function(r){return r.json();}).then(function(data){
roverData=data.rovers||{};pointCloudData=data.pointClouds||{};terrainData=data.terrain||{vertices:[],triangles:[]};
updatePointCloudBuffer();updateTerrainBuffer();
var keys=Object.keys(roverData);document.getElementById('roverCount').textContent=keys.length;
document.getElementById('connectionStatus').textContent='Connected';document.getElementById('statusDot').className='status-dot connected';
var btns=document.getElementById('roverButtons');btns.innerHTML='';
keys.forEach(function(id){var btn=document.createElement('button');btn.className='rover-btn'+(parseInt(id)==selectedRover?' active':'');
btn.id='rover-btn-'+id;btn.textContent='R'+id;btn.onclick=function(){selectRover(parseInt(id));};btns.appendChild(btn);});
var r=roverData[selectedRover];if(r&&r.valid){document.getElementById('roverInfoSection').style.display='block';
document.getElementById('posX').textContent=r.position.x.toFixed(1);document.getElementById('posY').textContent=r.position.y.toFixed(1);
document.getElementById('posZ').textContent=r.position.z.toFixed(1);document.getElementById('heading').textContent=(r.rotation?r.rotation.y.toFixed(1):'0')+'deg';}
}).catch(function(){document.getElementById('connectionStatus').textContent='Disconnected';document.getElementById('statusDot').className='status-dot disconnected';});}

document.addEventListener('keydown',function(e){if(e.key>='1'&&e.key<='5')selectRover(parseInt(e.key));
else if(e.key.toLowerCase()==='f')toggleFollow();else if(e.key.toLowerCase()==='r'){camYaw=-0.785;camPitch=-0.5;camDist=300;camTarget={x:200,y:0,z:200};}
else if(e.key.toLowerCase()==='g')toggleGrid();else if(e.key.toLowerCase()==='p')togglePoints();else if(e.key.toLowerCase()==='t')toggleTerrain();
else if(e.key==='Escape'&&followMode)toggleFollow();});

window.onresize=function(){canvas.width=window.innerWidth;canvas.height=window.innerHeight;gl.viewport(0,0,canvas.width,canvas.height);};
render();setInterval(pollData,200);updateCmdButtons();
</script></body></html>)HTML";
}

std::string WebServer::getThreeJSPage() {
    // Try to load from external file first (for development/hot reload)
    std::ifstream file("web_ui_3d.html");
    if (file.is_open()) {
        std::stringstream buffer;
        buffer << file.rdbuf();
        file.close();
        std::cout << "[WebServer] Loaded web_ui_3d.html from file" << std::endl;
        return buffer.str();
    }
    
    // Fallback to embedded HTML
    return R"HTML(<!DOCTYPE html>
<html><head><meta charset="UTF-8"><title>Rover Visualizer - Three.js</title>
<style>
*{margin:0;padding:0;box-sizing:border-box}
body{background:#0a0a12;overflow:hidden;font-family:'Segoe UI',system-ui,sans-serif}
#control-panel{position:fixed;top:15px;right:15px;background:linear-gradient(135deg,rgba(20,20,35,0.95),rgba(15,15,25,0.98));border-radius:12px;color:#e0e0e0;min-width:280px;z-index:1000;box-shadow:0 8px 32px rgba(0,0,0,0.6),inset 0 1px 0 rgba(255,255,255,0.05);border:1px solid rgba(255,255,255,0.08)}
#control-panel.minimized .panel-content{display:none}
.panel-header{display:flex;justify-content:space-between;align-items:center;padding:14px 18px;border-bottom:1px solid rgba(255,255,255,0.08);cursor:pointer}
.panel-title{font-weight:600;font-size:15px;background:linear-gradient(90deg,#f84,#fc6);-webkit-background-clip:text;-webkit-text-fill-color:transparent}
.minimize-btn{background:none;border:none;color:#666;font-size:20px;cursor:pointer}
.minimize-btn:hover{color:#fff}
.panel-content{padding:15px 18px}
.section{margin-bottom:14px;padding-bottom:12px;border-bottom:1px solid rgba(255,255,255,0.05)}
.section:last-child{border-bottom:none;margin-bottom:0}
.section-title{font-size:10px;color:#668;text-transform:uppercase;margin-bottom:10px;letter-spacing:1px;font-weight:600}
.rover-btn{background:rgba(40,40,60,0.8);border:1px solid rgba(80,80,120,0.3);color:#aab;padding:8px 14px;margin:3px;cursor:pointer;border-radius:6px;font-size:12px;transition:all 0.2s}
.rover-btn:hover{background:rgba(60,60,90,0.9);transform:translateY(-1px)}
.rover-btn.active{background:linear-gradient(135deg,#c62,#e84);border-color:#f95;color:#fff;box-shadow:0 2px 12px rgba(230,100,50,0.3)}
.cmd-btn{background:rgba(40,40,60,0.6);border:1px solid rgba(80,80,120,0.3);color:#99a;padding:6px 12px;margin:3px;cursor:pointer;border-radius:5px;font-size:11px}
.cmd-btn.on{background:linear-gradient(135deg,#2a6,#3b8);border-color:#4c9;color:#fff}
.info-row{display:flex;justify-content:space-between;font-size:12px;margin:4px 0}
.info-label{color:#668}
.info-value{color:#fa6;font-family:'Consolas',monospace;font-weight:500}
.status-dot{display:inline-block;width:8px;height:8px;border-radius:50%;margin-right:8px;box-shadow:0 0 8px currentColor}
.status-dot.connected{background:#4c8;color:#4c8}
.status-dot.disconnected{background:#c44;color:#c44}
.toggle-btn{background:rgba(40,40,60,0.6);border:1px solid rgba(80,80,120,0.3);color:#99a;padding:6px 12px;margin:3px;cursor:pointer;border-radius:5px;font-size:11px}
.toggle-btn.active{background:linear-gradient(135deg,#c62,#e84);border-color:#f95;color:#fff}
.shortcuts{font-size:10px;color:#557;line-height:1.8}
</style>
<script src="https://cdnjs.cloudflare.com/ajax/libs/three.js/r128/three.min.js"></script>
<script src="https://cdn.jsdelivr.net/npm/three@0.128.0/examples/js/controls/OrbitControls.js"></script>
</head><body>
<div id="control-panel">
<div class="panel-header" onclick="togglePanel()">
<span class="panel-title">Three.js Rover Viewer</span>
<button class="minimize-btn" id="minBtn">-</button>
</div>
<div class="panel-content">
<div class="section">
<div style="margin-bottom:10px"><span class="status-dot" id="statusDot"></span><span id="connectionStatus">Connecting...</span></div>
<div class="info-row"><span class="info-label">Rovers:</span><span class="info-value" id="roverCount">0</span></div>
<div class="info-row"><span class="info-label">Points:</span><span class="info-value" id="pointCount">0</span></div>
</div>
<div class="section">
<div class="section-title">Select Rover</div>
<div id="roverButtons"></div>
</div>
<div class="section" id="roverInfoSection" style="display:none">
<div class="section-title">Rover <span id="selectedRoverId">1</span></div>
<div class="info-row"><span class="info-label">X:</span><span class="info-value" id="posX">-</span></div>
<div class="info-row"><span class="info-label">Y:</span><span class="info-value" id="posY">-</span></div>
<div class="info-row"><span class="info-label">Z:</span><span class="info-value" id="posZ">-</span></div>
<div class="info-row"><span class="info-label">Heading:</span><span class="info-value" id="heading">-</span></div>
</div>
<div class="section">
<div class="section-title">Commands</div>
<div id="cmdButtons"></div>
</div>
<div class="section">
<div class="section-title">Display</div>
<button class="toggle-btn" id="followBtn" onclick="toggleFollow()">Follow</button>
<button class="toggle-btn active" id="gridBtn" onclick="toggleGrid()">Grid</button>
<button class="toggle-btn active" id="pointsBtn" onclick="togglePoints()">Points</button>
<button class="toggle-btn active" id="terrainBtn" onclick="toggleTerrain()">Terrain</button>
</div>
<div class="section">
<div class="section-title">Controls</div>
<div class="shortcuts">Left-drag: Orbit | Right-drag: Pan | Scroll: Zoom<br>1-5: Rover | F: Follow | R: Reset | G: Grid<br>P: Points | T: Terrain</div>
</div>
</div>
</div>
<script>
var selectedRover=1,followMode=false,showGrid=true,showPoints=true,showTerrain=true;
var roverData={},pointCloudData={},terrainData={vertices:[],triangles:[]},commandStates={};
var scene,camera,renderer,controls,grid,rovers={},pointClouds={},terrainMesh=null;
var roverColors=[0x33ee77,0xff8855,0x5599ff,0xdd55ff,0xffdd33];
var lastTerrainUpdate=0,terrainUpdateInterval=3000;

function init(){
scene=new THREE.Scene();
scene.background=new THREE.Color(0x0a0a12);
scene.fog=new THREE.Fog(0x0a0a12,500,3000);

camera=new THREE.PerspectiveCamera(60,window.innerWidth/window.innerHeight,1,15000);
camera.position.set(300,200,300);

renderer=new THREE.WebGLRenderer({antialias:true});
renderer.setSize(window.innerWidth,window.innerHeight);
renderer.setPixelRatio(Math.min(window.devicePixelRatio,2));
document.body.insertBefore(renderer.domElement,document.body.firstChild);

controls=new THREE.OrbitControls(camera,renderer.domElement);
controls.enableDamping=true;controls.dampingFactor=0.08;
controls.target.set(200,0,200);
controls.minDistance=10;controls.maxDistance=5000;
controls.maxPolarAngle=Math.PI*0.49;

grid=new THREE.GridHelper(1000,40,0x445566,0x222233);
scene.add(grid);

scene.add(new THREE.AmbientLight(0x555566));
var sun=new THREE.DirectionalLight(0xffffff,0.8);
sun.position.set(200,500,200);scene.add(sun);
var fill=new THREE.DirectionalLight(0x446688,0.3);
fill.position.set(-200,100,-200);scene.add(fill);

animate();
}

function createRover(id){
var group=new THREE.Group();
var color=roverColors[(parseInt(id)-1)%5];
var body=new THREE.Mesh(new THREE.BoxGeometry(5,2.5,4),new THREE.MeshPhongMaterial({color:color,shininess:60}));
body.position.y=1.25;group.add(body);
var nose=new THREE.Mesh(new THREE.ConeGeometry(0.8,2.5,8),new THREE.MeshPhongMaterial({color:0xffffff,emissive:0x444444}));
nose.rotation.x=-Math.PI/2;nose.position.set(0,1.25,2.8);group.add(nose);
var canvas=document.createElement('canvas');canvas.width=128;canvas.height=64;
var ctx=canvas.getContext('2d');
ctx.fillStyle='rgba(0,0,0,0.8)';ctx.fillRect(0,0,128,64);
ctx.fillStyle='#ffffff';ctx.font='bold 36px Arial';ctx.textAlign='center';ctx.fillText('R'+id,64,42);
var texture=new THREE.CanvasTexture(canvas);
var sprite=new THREE.Sprite(new THREE.SpriteMaterial({map:texture,transparent:true}));
sprite.position.y=6;sprite.scale.set(5,2.5,1);group.add(sprite);
scene.add(group);return group;
}

function updateRover(id,data){
if(!rovers[id])rovers[id]=createRover(id);
rovers[id].position.set(data.position.x,data.position.y,data.position.z);
if(data.rotation)rovers[id].rotation.y=-data.rotation.y*Math.PI/180;
}

function updatePointClouds(){
Object.keys(pointClouds).forEach(function(id){scene.remove(pointClouds[id]);pointClouds[id].geometry.dispose();});
pointClouds={};
var totalPoints=0;
Object.keys(pointCloudData).forEach(function(id){
var pts=pointCloudData[id];if(!pts||pts.length===0)return;
totalPoints+=pts.length;
var geo=new THREE.BufferGeometry();
var positions=new Float32Array(pts.length*3);
var colors=new Float32Array(pts.length*3);
var color=new THREE.Color(roverColors[(parseInt(id)-1)%5]);
for(var i=0;i<pts.length;i++){
positions[i*3]=pts[i][0];positions[i*3+1]=pts[i][1];positions[i*3+2]=pts[i][2];
colors[i*3]=color.r*0.7;colors[i*3+1]=color.g*0.7;colors[i*3+2]=color.b*0.7;
}
geo.setAttribute('position',new THREE.BufferAttribute(positions,3));
geo.setAttribute('color',new THREE.BufferAttribute(colors,3));
var mat=new THREE.PointsMaterial({size:2,vertexColors:true,sizeAttenuation:true});
var points=new THREE.Points(geo,mat);
points.visible=showPoints;
scene.add(points);pointClouds[id]=points;
});
document.getElementById('pointCount').textContent=totalPoints.toLocaleString();
}

function updateTerrainMesh(){
var now=Date.now();
if(now-lastTerrainUpdate<terrainUpdateInterval)return;
if(!terrainData.vertices||terrainData.vertices.length<3||!terrainData.triangles||terrainData.triangles.length===0)return;
var maxIdx=terrainData.vertices.length-1;
for(var i=0;i<terrainData.triangles.length;i++){
var tri=terrainData.triangles[i];
if(tri[0]>maxIdx||tri[1]>maxIdx||tri[2]>maxIdx||tri[0]<0||tri[1]<0||tri[2]<0)return;}
lastTerrainUpdate=now;
if(terrainMesh){scene.remove(terrainMesh);terrainMesh.geometry.dispose();terrainMesh=null;}
var geo=new THREE.BufferGeometry();
var positions=[];var colors=[];
terrainData.triangles.forEach(function(tri){
for(var i=0;i<3;i++){
var v=terrainData.vertices[tri[i]];
if(v){positions.push(v[0],v[1],v[2]);
var h=Math.max(0,Math.min(1,(v[1]+10)/40));
colors.push(0.2+h*0.3,0.5+h*0.2,0.3+h*0.15);}}
});
if(positions.length===0)return;
geo.setAttribute('position',new THREE.BufferAttribute(new Float32Array(positions),3));
geo.setAttribute('color',new THREE.BufferAttribute(new Float32Array(colors),3));
geo.computeVertexNormals();
var mat=new THREE.MeshPhongMaterial({vertexColors:true,side:THREE.DoubleSide,flatShading:true,shininess:10});
terrainMesh=new THREE.Mesh(geo,mat);
terrainMesh.visible=showTerrain;
scene.add(terrainMesh);
}

function selectRover(id){selectedRover=id;
document.querySelectorAll('.rover-btn').forEach(function(b){b.classList.remove('active');});
var btn=document.getElementById('rover-btn-'+id);if(btn)btn.classList.add('active');
document.getElementById('selectedRoverId').textContent=id;updateCmdButtons();
if(!followMode&&roverData[id]&&roverData[id].valid)controls.target.set(roverData[id].position.x,0,roverData[id].position.z);}

function toggleFollow(){followMode=!followMode;document.getElementById('followBtn').classList.toggle('active',followMode);controls.enabled=!followMode;}
function toggleGrid(){showGrid=!showGrid;grid.visible=showGrid;document.getElementById('gridBtn').classList.toggle('active',showGrid);}
function togglePoints(){showPoints=!showPoints;Object.values(pointClouds).forEach(function(p){p.visible=showPoints;});document.getElementById('pointsBtn').classList.toggle('active',showPoints);}
function toggleTerrain(){showTerrain=!showTerrain;if(terrainMesh)terrainMesh.visible=showTerrain;document.getElementById('terrainBtn').classList.toggle('active',showTerrain);}
function togglePanel(){document.getElementById('control-panel').classList.toggle('minimized');document.getElementById('minBtn').textContent=document.getElementById('control-panel').classList.contains('minimized')?'+':'-';}

function sendCommand(roverId,cmdId){var key=roverId+'_'+cmdId;commandStates[key]=!commandStates[key];updateCmdButtons();
fetch('/api/command?rover='+roverId+'&cmd='+cmdId+'&state='+(commandStates[key]?1:0)).catch(function(){});}

function updateCmdButtons(){var html='';for(var i=0;i<4;i++){var key=selectedRover+'_'+i;var on=commandStates[key]||false;
html+='<button class="cmd-btn'+(on?' on':'')+'" onclick="sendCommand('+selectedRover+','+i+')">CMD'+(i+1)+'</button>';}
document.getElementById('cmdButtons').innerHTML=html;}

function pollData(){fetch('/api/roverData').then(function(r){return r.json();}).then(function(data){
roverData=data.rovers||{};
var newPoints=data.pointClouds||{};var newTerrain=data.terrain||{vertices:[],triangles:[]};
var pointsChanged=JSON.stringify(newPoints)!==JSON.stringify(pointCloudData);
var terrainChanged=JSON.stringify(newTerrain)!==JSON.stringify(terrainData);
pointCloudData=newPoints;terrainData=newTerrain;
if(pointsChanged)updatePointClouds();if(terrainChanged)updateTerrainMesh();
var keys=Object.keys(roverData);document.getElementById('roverCount').textContent=keys.length;
document.getElementById('connectionStatus').textContent='Connected';document.getElementById('statusDot').className='status-dot connected';
var btns=document.getElementById('roverButtons');btns.innerHTML='';
keys.forEach(function(id){var btn=document.createElement('button');btn.className='rover-btn'+(parseInt(id)==selectedRover?' active':'');
btn.id='rover-btn-'+id;btn.textContent='R'+id;btn.onclick=function(){selectRover(parseInt(id));};btns.appendChild(btn);
if(roverData[id].valid)updateRover(id,roverData[id]);});
var r=roverData[selectedRover];if(r&&r.valid){document.getElementById('roverInfoSection').style.display='block';
document.getElementById('posX').textContent=r.position.x.toFixed(1);document.getElementById('posY').textContent=r.position.y.toFixed(1);
document.getElementById('posZ').textContent=r.position.z.toFixed(1);document.getElementById('heading').textContent=(r.rotation?r.rotation.y.toFixed(1):'0')+'deg';
if(followMode&&rovers[selectedRover]){var pos=rovers[selectedRover].position;var h=(r.rotation?r.rotation.y:0)*Math.PI/180;
camera.position.set(pos.x-80*Math.sin(h),pos.y+40,pos.z-80*Math.cos(h));camera.lookAt(pos);}}
}).catch(function(){document.getElementById('connectionStatus').textContent='Disconnected';document.getElementById('statusDot').className='status-dot disconnected';});}

function animate(){requestAnimationFrame(animate);if(!followMode)controls.update();renderer.render(scene,camera);}

document.addEventListener('keydown',function(e){if(e.key>='1'&&e.key<='5')selectRover(parseInt(e.key));
else if(e.key.toLowerCase()==='f')toggleFollow();else if(e.key.toLowerCase()==='r'){camera.position.set(300,200,300);controls.target.set(200,0,200);}
else if(e.key.toLowerCase()==='g')toggleGrid();else if(e.key.toLowerCase()==='p')togglePoints();else if(e.key.toLowerCase()==='t')toggleTerrain();
else if(e.key==='Escape'&&followMode)toggleFollow();});

window.addEventListener('resize',function(){camera.aspect=window.innerWidth/window.innerHeight;camera.updateProjectionMatrix();renderer.setSize(window.innerWidth,window.innerHeight);});

init();setInterval(pollData,200);updateCmdButtons();
</script></body></html>)HTML";
}
