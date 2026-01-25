import struct

def create_test_bmp(filename, width, height):
    # BMP Header
    file_size = 14 + 40 + (width * 3 + (4 - (width * 3) % 4) % 4) * height
    reserved = 0
    offset = 54
    
    bmp_header = struct.pack('<2sIHHI', b'BM', file_size, 0, 0, offset)
    
    # DIB Header
    dib_header = struct.pack('<IiiHHIIIIII', 40, width, height, 1, 24, 0, 0, 2835, 2835, 0, 0)
    
    padding = (4 - (width * 3) % 4) % 4
    
    with open(filename, 'wb') as f:
        f.write(bmp_header)
        f.write(dib_header)
        
        # Write generic red pixels (BGR: 0, 0, 255)
        row = b'\x00\x00\xFF' * width + b'\x00' * padding
        for _ in range(height):
            f.write(row)
            
if __name__ == '__main__':
    create_test_bmp('test.bmp', 100, 100)
    print("Created test.bmp")
