import sys
from PIL import Image

def convert_to_32bit_bmp(input_path, output_path):
    try:
        img = Image.open(input_path)
        # Convert to RGBA (32-bit)
        rgba = img.convert('RGBA')
        
        # Resize to exactly 1280x800 as detected from fbset
        rgba = rgba.resize((1280, 800), Image.Resampling.LANCZOS)
        
        # Save as BMP. Pillow supports 32-bit BMP if the mode is 'RGBA'.
        rgba.save(output_path, 'BMP')
        print(f"Successfully converted {input_path} to {output_path} (32-bit BMP)")
    except Exception as e:
        print(f"Error: {e}")
        sys.exit(1)

if __name__ == "__main__":
    if len(sys.argv) < 3:
        print("Usage: convert_to_32bit_bmp.py <input_png> <output_bmp>")
    else:
        convert_to_32bit_bmp(sys.argv[1], sys.argv[2])
