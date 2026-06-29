import serial
import time
import cv2
import numpy as np
from wave_print import get_curve, get_letter_curve

class SerialSender():
    def __init__(self, test=False):
        self.test = test
        if not self.test:
            self.ser = serial.Serial('COM73', 115200, timeout=0.2)
        self.run_main_loop()

    def send_line(self, line):
        if self.test:
            print(line)       
        else:
            # print("Sending:", line)
            self.ser.write((line + "\n").encode())
            self.ser.flush()

            start = time.time()
            while time.time() - start < 3:
                msg = self.ser.readline().decode(errors="ignore").strip()
                # if msg:
                #     print("Arduino:", msg)
                if msg == "ACK":
                    return True

            print("Timeout waiting for ACK")
            return False

    def drawImage(self, source, path_or_numpy="path", phase_offset=0, spacing=3, color=None, amplitude=1, skip_n_rows=0, scaling=1, freq=15):
        print("sending")
        self.send_line("START")

        if path_or_numpy == "text":
            xs, ys, _, _ = get_letter_curve(source, scale=scaling)
        
        else:
            xs, ys, _, _ = get_curve(source, path_or_numpy, phase_offset=phase_offset, spacing=spacing, color=color, amplitude=amplitude, freq=freq, skip_n_rows=skip_n_rows)
        
        self.send_xys(xs, ys)
    
    def send_xys(self, xs, ys):
        self.send_line(str(len(xs)))
        
        steps_per_mm = 99
        i = 0
        rem_x = 0.0
        rem_y = 0.0

        prev_x = xs[0]
        prev_y = ys[0]

        for x, y in zip(xs[1:], ys[1:]):
            i += 1

            dx = (x - prev_x) + rem_x
            dy = (y - prev_y) + rem_y

            # Convert intended movement to whole motor steps
            sx = round(dx * steps_per_mm)
            sy = round(dy * steps_per_mm)

            # Convert back to mm to send to controller
            dx_send = sx / steps_per_mm
            dy_send = sy / steps_per_mm

            # Preserve unsent error
            rem_x = dx - dx_send
            rem_y = dy - dy_send

            if (not self.test) or (i % 10 == 0):
                self.send_line(f"{dx_send:.6f}")
                self.send_line(f"{dy_send:.6f}")

            prev_x = x
            prev_y = y
        self.send_line("END")

    def run_main_loop(self):

        if self.test:
            self.drawImage1()

        else:
            done = False
            while not done:
                try:
                    msg = self.ser.readline().decode(errors="ignore").strip()
                    if msg:
                        if msg == "REQUESTIMAGE0":
                            text =  "Twenty six letters means I can now write everything-" \
                                    "The quick brown fox jumped over the lazy dog     -" \
                                    "sphinx of black quartz judge my vow             "
                            self.drawImage(text, "text", scaling = .022)

                        elif msg == "REQUESTIMAGE1":
                            # self.drawImage("monalisa.jpg", "path", offset = 2*3.14/3, spacing=4, color="yellow", amplitude=0.8)
                            # self.drawImage("monalisa.jpg", "path", offset = 4*3.14/3, spacing=4, color="magenta", amplitude=0.8)
                            # self.drawImage("monalisa.jpg", "path", offset = 0, spacing=4, color="cyan", amplitude=.8)
                            # self.drawImage("monalisa.jpg", "path", phase_offset = 0, spacing=2, freq=15)
                            self.drawImage("images/elvis.jpg", "path", phase_offset = 0, spacing=4, freq=10)
                            

                        
                except KeyboardInterrupt:
                    done = True
                    break

            self.ser.close()

if __name__ == "__main__":
    ss = SerialSender()
