#include <iostream>
#include <vector>
#include <string>
#include <sstream>
#include <fstream>
#include <cmath>
using namespace std;


//Vector declarations
    //Acceleration Vectors
vector<float> accel_angle;

    //Gyro Vectors
vector<float> gyro_x; //rad/s
vector<float> dt_vect;

//needed global doubles
double dt;
double angle = 0.0f;
double A = 0.9f;
int vect_size;

vector<string> getNextLineAndSplitIntoTokens(std::istream& str){
    vector<string> result;
    string line;
    getline(str, line);

    std::stringstream lineStream(line);
    std::string cell;

    while(std::getline(lineStream, cell, ',')){
        result.push_back(cell);
    }
    if (!lineStream && cell.empty()){
        result.push_back("");
    }

    return result;
}

void fileParser(string a_file, string g_file){
    std::ifstream accel_file(a_file);
    if (!accel_file) {
        std::cerr << "Could not open the file\n";
        return;
    }

    std::ifstream gyro_file(g_file);
    if(!gyro_file) {
        std::cerr << "Could not open the file \n";
        return;
    }
    //Skip header line with text to prevent error
    getNextLineAndSplitIntoTokens(accel_file);
    getNextLineAndSplitIntoTokens(gyro_file);


    while (accel_file.peek() != EOF) {
        vector<string> row = getNextLineAndSplitIntoTokens(accel_file);
        float temp_y = stof(row[2]);
        float temp_z = stof(row[3]);
        float temp_angle = atan2(temp_y, temp_z);

        accel_angle.push_back(temp_angle);
    }

    while(gyro_file.peek() != EOF) {
       vector<string> row = getNextLineAndSplitIntoTokens(gyro_file);
       float temp_x = stof(row[1]);
       float temp_dt = stof(row[0]);
       gyro_x.push_back(temp_x);
       dt_vect.push_back(temp_dt);
    }

    vect_size = (gyro_x.size() < accel_angle.size()) ? gyro_x.size() : accel_angle.size();
}

int main() {
    ofstream output("output_cpp.txt");
    fileParser("Accel_53.csv", "Gyro_53.csv");

    for( int i = 0; i < vect_size; i++){
        if( i == 0){
            dt = 0.01f;
        }
        else{
            dt = dt_vect[i] - dt_vect[i-1];
        }
        //Prediction
        double angle_pred = angle + gyro_x[i] *dt;
        
        //Measured (accel_angle)

        //Filtered
        angle = A * (angle_pred) + (1-A) * accel_angle[i];

        std::cout<<"Prediction: " << angle_pred <<" Measured: "<< accel_angle[i] << " Filtered: " << angle<< endl;
        output <<"Prediction: " << angle_pred <<" Measured: "<< accel_angle[i] << " Filtered: " << angle<< endl;

    }

    

}

