import struct
import sys

def analyze_contrast_map(filename):
    with open(filename, 'rb') as f:
        data = f.read()
    
    # Parse BMP Header
    pixel_offset = struct.unpack_from('<I', data, 10)[0]
    width = struct.unpack_from('<i', data, 18)[0]
    height = struct.unpack_from('<i', data, 22)[0]
    
    is_top_down = height < 0
    height = abs(height)
    
    print(f"Analyzing {filename}: {width}x{height}, Data Offset: {pixel_offset}")
    
    padding = (4 - (width * 3) % 4) % 4
    stride = (width * 3) + padding
    
    # Create simple ASCII grid
    # We want to visualize the top-left corner where text should be (e.g. 100x50 area)
    
    grid_h = min(height, 50)
    grid_w = min(width, 100)
    
    print(f"Visualizing Top-Left {grid_w}x{grid_h} area:\n")
    print("-" * grid_w)
    
    pixel_data = data[pixel_offset:]
    
    for y in range(grid_h):
        line = ""
        # Calculate row in file
        if is_top_down:
            row_idx = y
        else:
            row_idx = (height - 1) - y
            
        row_start = row_idx * stride
        
        for x in range(grid_w):
            idx = row_start + (x * 3)
            # Read Green channel (idx+1)
            # If 255 (Green), mark as '#'
            b, g, r = struct.unpack_from('BBB', pixel_data, idx)
            if g == 255 and b == 0 and r == 0:
                line += "#"
            else:
                line += " "
        
        print(line)
        
    print("-" * grid_w)

if __name__ == "__main__":
    if len(sys.argv) < 2:
        print("Usage: python verify_visual_stego.py <contrast_map.bmp>")
    else:
        analyze_contrast_map(sys.argv[1])
