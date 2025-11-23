#!/usr/bin/env python3
"""
Convert PDF to Markdown
"""
import sys

try:
    import pdfplumber
    HAS_PDFPLUMBER = True
except ImportError:
    HAS_PDFPLUMBER = False

try:
    import fitz  # PyMuPDF
    HAS_PYMUPDF = True
except ImportError:
    HAS_PYMUPDF = False

try:
    from PyPDF2 import PdfReader
    HAS_PYPDF2 = True
except ImportError:
    HAS_PYPDF2 = False

def convert_with_pdfplumber(pdf_path):
    """Convert PDF using pdfplumber"""
    markdown_content = []
    
    with pdfplumber.open(pdf_path) as pdf:
        for page_num, page in enumerate(pdf.pages, 1):
            markdown_content.append(f"# Page {page_num}\n")
            text = page.extract_text()
            if text:
                markdown_content.append(text)
            markdown_content.append("\n---\n")
    
    return "\n".join(markdown_content)

def convert_with_pymupdf(pdf_path):
    """Convert PDF using PyMuPDF (best quality)"""
    doc = fitz.open(pdf_path)
    markdown_content = []
    
    for page_num, page in enumerate(doc, 1):
        markdown_content.append(f"# Page {page_num}\n")
        text = page.get_text("text")
        markdown_content.append(text)
        markdown_content.append("\n---\n")
    
    doc.close()
    return "\n".join(markdown_content)

def convert_with_pypdf2(pdf_path):
    """Convert PDF using PyPDF2 (basic)"""
    markdown_content = []
    
    with open(pdf_path, 'rb') as file:
        reader = PdfReader(file)
        for page_num, page in enumerate(reader.pages, 1):
            markdown_content.append(f"# Page {page_num}\n")
            text = page.extract_text()
            markdown_content.append(text)
            markdown_content.append("\n---\n")
    
    return "\n".join(markdown_content)

def main():
    pdf_path = "challenge_statement.pdf"
    output_path = "challenge_statement.md"
    
    if HAS_PDFPLUMBER:
        print("Using pdfplumber for conversion...")
        content = convert_with_pdfplumber(pdf_path)
    elif HAS_PYMUPDF:
        print("Using PyMuPDF for conversion...")
        content = convert_with_pymupdf(pdf_path)
    elif HAS_PYPDF2:
        print("Using PyPDF2 for conversion...")
        content = convert_with_pypdf2(pdf_path)
    else:
        print("No PDF library found. Installing pdfplumber...")
        import subprocess
        subprocess.check_call([sys.executable, "-m", "pip", "install", "pdfplumber", "-q"])
        import pdfplumber
        content = convert_with_pdfplumber(pdf_path)
    
    with open(output_path, 'w', encoding='utf-8') as f:
        f.write(content)
    
    print(f"Successfully converted {pdf_path} to {output_path}")

if __name__ == "__main__":
    main()
