# Complementary filter program idea
# angle = A * (angle + gyro * dt) + (1-A) * accel_angle
# A is the weight so large A means trust the quick changes small means trust the infrequent ones
import csv
import math
import matplotlib.pyplot as plt
import numpy as np
rows, cols = 3,4
i = 0
gyro_arr = []
with open('Gyro_orthog.csv', newline='') as csvfile:
    spamreader = csv.reader(csvfile, delimiter=',', quotechar='|')
    for row in spamreader:
        if i == 0:
            i = i +1;
            continue;
        gyro_arr.append(row)

i = 0
accel_arr = []
with open('Accel_orthog.csv', newline='') as csvfile:
    spamreader = csv.reader(csvfile, delimiter=',',quotechar='|')
    for row in spamreader:
        if i == 0:
            i = i +1
            continue;
        accel_arr.append(row)
        

#6097
A = 0.9
first = True
accel_angle = []
for x in range (5874):
    accel_angle.append(math.atan2(float(accel_arr[x][2]), float(accel_arr[x][3]))) 

gyro_angle = []
for gyro in gyro_arr:
    gyro_angle.append(float(gyro[1]))

# actual filter calculations
angle = accel_angle[0]  # start from the first accelerometer reading instead of 0
x_filter = np.array([float(row[0]) for row in gyro_arr[:6097]])  # time (s)
y_filter = np.array([])
y_accel = np.array([])
y_gyro = np.array([])
gyro_only = accel_angle[0]  # gyro integrated by itself, never corrected by the accelerometer

with open("output.txt", "w") as f:
    for x in range(5874):
        if x == 0:
            dt_accel = 0.01
        else:
            dt_accel = float(gyro_arr[x][0]) - float(gyro_arr[x-1][0])
        angle_pred = angle + gyro_angle[x] *dt_accel
        gyro_only += gyro_angle[x] * dt_accel
        print("Prediction: ", angle_pred, " Measured: ", accel_angle[x], " Filtered: ",angle, "\n")
        angle = A * (angle_pred) + (1-A) * accel_angle[x]
        f.write("Prediction: ")
        f.write(str(angle_pred))
        f.write(" Measured: ")
        f.write(str(accel_angle[x]))
        f.write(" Filtered: ")
        f.write(str(angle))
        f.write("\n")
        y_filter = np.append(y_filter, angle)
        y_accel = np.append(y_accel, accel_angle[x])
        y_gyro = np.append(y_gyro, gyro_only)
        
# one figure per signal, all on the same y scale so they can be compared
plots = [
    (y_accel, "green", "Acceleration Angle"),
    (y_gyro, "blue", "Gyro Angle"),
    (y_filter, "red", "Filtered Angle"),
]
all_angles = np.concatenate([y_accel, y_gyro, y_filter])
for y, color, title in plots:
    plt.figure(title)
    plt.plot(x_filter, y, color=color)
    plt.title(title)
    plt.xlabel("Time (s)")
    plt.ylabel("Angle (rad)")
    plt.ylim(all_angles.min(), all_angles.max())
plt.show()
