from PIL import Image
import os
import numpy as np

def convert_image_to_bitmap(image_path, output_dir="./macro_pad/web/images/bitmap/"):
    """
    Convert PNG or JPG image to bitmap array and save as text file.
    
    Args:
        image_path: Path to the input image (PNG or JPG)
        output_dir: Directory to save the bitmap array
    """
    # check if image exists
    if not os.path.exists(image_path):
        print(f"Error: Image file not found at {image_path}")
        return False
    # Create output directory if it doesn't exist
    os.makedirs(output_dir, exist_ok=True)
    
    # Open image and convert to grayscale
    try:
        img = Image.open(image_path).convert("L")
         # Convert to numpy array
        img_array = np.array(img)
        
        # Create output filename
        base_name = os.path.splitext(os.path.basename(image_path))[0]
        output_path = os.path.join(output_dir, f"{base_name}_bitmap.txt")
        
        # Save as text file
        with open(output_path, "w") as f:
            f.write(str(img_array.tolist()))
        
        print(f"Bitmap saved to {output_path}")
        return True
    except Exception as e:
        print(f"Error opening image: {e}")
        return False
    



# if __name__ == "__main__":
#     # Example usage
#     image_file = "B:\\Dokumente\\Projekte\\FreeDesk\\macro_pad\\web\\images\\upload\\display_0.png"
#     if not os.path.exists(image_file):
#         print(f"Error: Image file not found at {image_file}")
#     else:
#         convert_image_to_bitmap(image_file)