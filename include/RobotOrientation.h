#ifndef ROBOT_ORIENTATION_H
#define ROBOT_ORIENTATION_H

//保存robot的三维旋转姿态
struct RobotOrientation{
    double yaw = 0.0;//水平旋转角度，绕z轴
    double pitch = 0.0;//前后倾斜角度，绕局部Y轴
    double roll = 0.0;//左右倾斜角度，绕局部x轴
};

#endif