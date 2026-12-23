#include "AABB.h"
#include <iostream>
#include <cassert>

int main(){

    // 创建第一个碰撞箱，范围为0~100
    AABB boxA{0, 100, 0, 100, 0, 100};

    // 测试1：两个碰撞箱完全重叠
    AABB boxB{0, 100, 0, 100, 0, 100};
    assert(isAABBOverlap(boxA, boxB));

    // 测试2：两个碰撞箱部分重叠
    AABB boxC{50, 150, 50, 150, 50, 150};
    assert(isAABBOverlap(boxA, boxC));

    // 测试3：X轴方向完全分离
    AABB boxD{101, 200, 0, 100, 0, 100};
    assert(!isAABBOverlap(boxA, boxD));

    // 测试4：Y轴方向完全分离
    AABB boxE{0, 100, 101, 200, 0, 100};
    assert(!isAABBOverlap(boxA, boxE));

    // 测试5：Z轴方向完全分离
    AABB boxF{0, 100, 0, 100, 101, 200};
    assert(!isAABBOverlap(boxA, boxF));

    // 测试6：两个碰撞箱刚好接触边界
    AABB boxG{100, 200, 0, 100, 0, 100};
    assert(!isAABBOverlap(boxA, boxG));

    std::cout << "AABB overlap test passed!" << std::endl;

    return 0;
}
