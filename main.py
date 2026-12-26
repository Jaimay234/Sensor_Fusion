# Complementary filter program idea
# angle = A * (angle + gyro * dt) + (1-A) * accel_angle
# A is the weight so large A means trust the quick changes small means trust the infrequent ones
import csv
import math
rows, cols = 3,4
i = 0
gyro_arr = []
with open('gyro_data.csv', newline='') as csvfile:
    spamreader = csv.reader(csvfile, delimiter=',', quotechar='|')
    for row in spamreader:
        if i == 0:
            i = i +1;
            continue;
        gyro_arr.append(row)

i = 0
accel_arr = []
with open('accel_data.csv', newline='') as csvfile:
    spamreader = csv.reader(csvfile, delimiter=',',quotechar='|')
    for row in spamreader:
        if i == 0:
            i = i +1
            continue;
        accel_arr.append(row)
        

dt = 0.01
angle = 0
A = 0.9
accel_angle = []
for accel in accel_arr:
    accel_angle.append(math.atan2(float(accel[2]), float(accel[3])))

gyro_angle = []
for gyro in gyro_arr:
    gyro_angle.append(float(gyro[1]))

# actual filter calculations
for x in range(6097):
    angle_pred = angle + gyro_angle[x] *dt
    print("Prediction: ", angle_pred, " Measured: ", accel_angle[x], " Actual: ",angle, "\n")
    angle = A * (angle_pred) + (1-A) * accel_angle[x]
    with open("output.txt", "a") as f:
        f.write(str(angle))
        #f.write("\n")