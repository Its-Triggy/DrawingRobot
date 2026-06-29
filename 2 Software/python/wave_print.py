import cv2
import numpy as np
from matplotlib import pyplot as plt

def scale_to_A4(image, scale=1):
    A4_h = int(scale * 3508)
    A4_w = int(scale * 2480)

    background = np.ones((A4_h, A4_w, 3), dtype=np.uint8) * 150

    img_h, img_w = image.shape[:2]

    # Scale so the image covers the full A4 area
    scale_factor = max(A4_w / img_w, A4_h / img_h)

    scaled_w = int(img_w * scale_factor)
    scaled_h = int(img_h * scale_factor)

    resized_image = cv2.resize(image, (scaled_w, scaled_h))

    # Crop excess equally from both sides
    y0 = (scaled_h - A4_h) // 2
    x0 = (scaled_w - A4_w) // 2

    cropped = resized_image[y0:y0 + A4_h, x0:x0 + A4_w]

    return cropped

def pixelate(image, shape):
    height, width = image.shape[:2]
    small = cv2.resize(image, shape, interpolation=cv2.INTER_LINEAR)
    large = cv2.resize(small, (width, height), interpolation=cv2.INTER_NEAREST)
    return small, large

def get_row_curve(row, spacing, from_right=True, phase_offset=0, random_start=False, amplitude=1, freq=10):
    if from_right:
        row = row[::-1]

    sampling = 40
    if random_start: phase_offset = np.random.random()*2*3.1415 
    xs = np.array([])
    ys = np.array([])

    for i, pixel in enumerate(row):
        # brightness = (pixel / 255)
        brightness = (1 - pixel / 255)
        # brightness = brightness**1.2
        # if brightness < 0.25: brightness = 0
        if from_right:
            idx = (len(row)-1) - i 
            local_xs = np.arange((idx+1)*sampling, idx*sampling, -1) / sampling * spacing
        else:
            idx = i
            local_xs = np.arange(idx*sampling, (idx+1)*sampling) / sampling * spacing
        local_ys = np.sin(local_xs * freq / spacing + phase_offset) * spacing/2 * brightness * amplitude

        xs = np.hstack([xs, local_xs])
        ys = np.hstack([ys, local_ys])

    return xs, ys

def rgb_cmy_gray(img_rgb):
    """
    Returns grayscale CMY plates where:
    black = full ink/color component
    white = no ink/color component
    """
    img = img_rgb.astype(np.float32) / 255.0

    r = img[:, :, 0]
    g = img[:, :, 1]
    b = img[:, :, 2]

    # CMY components: more cyan where red is low, etc.
    C = 1.0 - r
    M = 1.0 - g
    Y = 1.0 - b

    # K = np.minimum.reduce([C, M, Y])

    # C = np.clip(C - K * 0.8, 0, 1)
    # M = np.clip(M - K * 0.8, 0, 1)
    # Y = np.clip(Y - K * 0.8, 0, 1)

    # Convert to grayscale plates:
    # full component -> black, no component -> white
    R_gray = ((r) * 255).astype(np.uint8)
    G_gray = ((g) * 255).astype(np.uint8)
    B_gray = ((b) * 255).astype(np.uint8)
    C_gray = ((1.0-C) * 255).astype(np.uint8)
    M_gray = ((1.0-M) * 255).astype(np.uint8)
    Y_gray = ((1.0-Y) * 255).astype(np.uint8)

    return R_gray, G_gray, B_gray, C_gray, M_gray, Y_gray

def get_curve(source, path_or_numpy="path", phase_offset= 0, spacing=4, buffer=45, skip_n_rows=0, color=None, amplitude=1, freq=10, y_offset=0):
    if path_or_numpy == "path":
        image = cv2.imread(source)
        if image is None:
            raise AssertionError
        image = cv2.cvtColor(image, cv2.COLOR_BGR2RGB)
    elif path_or_numpy == "numpy":
        image = source
    else:
        print("path_or_source must be 'path' or 'numpy")
        raise NameError
    
    image = scale_to_A4(image, 0.25)

    color_dict = {"red":0, "green":1, "blue":2, "cyan":3, "magenta":4, "yellow":5}
    if color is None:
        gray_image = cv2.cvtColor(image, cv2.COLOR_BGR2GRAY)
    elif color in color_dict.keys(): 
        gray_image = rgb_cmy_gray(image)[color_dict[color]]
    else:
        print("Color not recognized.")
        return

    map_, gray_image = pixelate(gray_image, ((210-buffer)//spacing, (297-buffer)//spacing))

    all_xs = np.array([])
    all_ys = np.array([])
    for n, row in enumerate(map_):
        if n<skip_n_rows:
            continue
        even = n%2==0
        xs, ys = get_row_curve(row, spacing, from_right=even, phase_offset = phase_offset, random_start=False, amplitude=amplitude, freq=freq)
        ys = ys-(n*spacing) + y_offset
        all_xs = np.hstack([all_xs, xs])
        all_ys = np.hstack([all_ys, ys])

    return all_xs, all_ys, gray_image, len(xs)

def get_letter_row_curve(message, scale = 0.5):
    
    xs = np.array([])
    ys = np.array([])

    for char in message:
        if char == " ": char = "space"
        if char == ".": char = "period"
        if char == ",": char = "comma"

        with open(f"letter_output/{char.lower()}.csv") as f:
            pairs = f.readlines()[1:]
        
        local_xs = np.array([float(pair.split(",")[0]) for pair in pairs])
        local_ys = -np.array([float(pair.split(",")[1]) for pair in pairs])

        local_ys[-4] = (local_ys[-4] + local_ys[-3]) / 2
        local_ys[-3] = (local_ys[-3] + local_ys[-2]) / 2
        local_ys[-2] = (local_ys[-2] + local_ys[0]) / 2
        local_ys[-1] = local_ys[0]

        local_xs *= scale
        local_ys *= scale

        if len(xs) > 0:
            local_xs += (xs[-1] - local_xs[0])
            local_ys += (ys[-1] - local_ys[0])
        
        
        xs = np.hstack([xs, local_xs])
        ys = np.hstack([ys, local_ys])

    return xs, ys, None, len(xs)

def get_letter_curve(message, scale=0.5):
    xs = np.array([])
    ys = np.array([])

    for n, row in enumerate(message.split("-")):
        even = n % 2 == 0
        row_ = row

        row_xs, row_ys, _, _ = get_letter_row_curve(row_, scale = scale)

        if len(row_xs) == 0:
            continue

        if not even:
            row_xs = row_xs[::-1]
            row_ys = row_ys[::-1]

        # normalize row to start at x=0, y=0
        row_xs = row_xs - row_xs[0]
        row_ys = row_ys - row_ys[0]

        # place row on its own baseline
        if even:
            row_xs = row_xs
        else:
            row_xs = row_xs + xs.max() if len(xs) else row_xs

        row_ys = row_ys - n * 350 * scale

        xs = np.hstack([xs, row_xs])
        ys = np.hstack([ys, row_ys])

    return xs, ys, None, len(xs)

def get_xy_curve(path, scale=0.5):
    xs = np.array([])
    ys = np.array([])


    with open(path) as f:
        pairs = f.readlines()[1:]
    
    xs = np.array([float(pair.split(",")[0]) for pair in pairs])
    ys = -np.array([float(pair.split(",")[1]) for pair in pairs])

    a4_scaling_x = 210 / (np.max(xs) - np.min(xs))
    a4_scaling_y = 297 / (np.max(ys) - np.min(ys))

    a4_scaling = min({a4_scaling_x, a4_scaling_y})

    xs *= a4_scaling
    ys *= a4_scaling

    xs *= scale
    ys *= scale

    return xs, ys, None, len(xs)

if __name__ == "__main__":
    EXAMPLE = 1

    if EXAMPLE == 1:
        xs1, ys1, gray_image, row_len = get_curve("images/monalisa.jpg", "path", phase_offset = 0*3.14/3, spacing=5, color="cyan",    amplitude=.6, freq=15)
        xs2, ys2, gray_image, row_len = get_curve("images/monalisa.jpg", "path", phase_offset = 2*3.14/3, spacing=5, color="yellow",  amplitude=1, freq=15)
        xs3, ys3, gray_image, row_len = get_curve("images/monalisa.jpg", "path", phase_offset = 4*3.14/3, spacing=5, color="magenta", amplitude=.8, freq=15)
        xs4, ys4, gray_image, row_len = get_curve("images/monalisa.jpg", "path", phase_offset = 0, spacing=2, freq=15)

        plt.plot(xs1, ys1, color=(0, .7, 1), alpha=1, linewidth=3)
        plt.plot(xs2, ys2, color=(1, 1, 0), alpha=.7, linewidth=3)
        plt.plot(xs3, ys3, color=(1, 0, 1), alpha=.5, linewidth=3)
        plt.plot(xs4, ys4, color=(0, 0, 0), alpha=1, linewidth=1)

        plt.axis('scaled')
        plt.show()

        cv2.imshow("img", gray_image)
        cv2.waitKey(0)
        cv2.destroyAllWindows()

    elif EXAMPLE ==2:
        text = "  abcd efgh  -" \
               "  ijkl mnop  "

        xs, ys, gray_image, row_len = get_letter_curve(text)
        plt.plot(xs, ys, color="k", alpha=1, linewidth=1)

        plt.axis('scaled')
        plt.show()


    
