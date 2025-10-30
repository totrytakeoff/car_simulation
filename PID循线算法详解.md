# 🚗 PID循线算法完整解析

## 📋 目录
1. [算法概述](#算法概述)
2. [传感器配置](#传感器配置)
3. [核心算法流程](#核心算法流程)
4. [PID控制详解](#pid控制详解)
5. [动态速度调整](#动态速度调整)
6. [参数调优指南](#参数调优指南)
7. [代码实现](#代码实现)
8. [常见问题](#常见问题)

---

## 算法概述

### 设计目标
- 让小车沿着黄色引导线精确行驶
- 使用8路灰度传感器检测线的位置
- 通过PID控制算法实时修正偏差
- 在直道和弯道都能稳定行驶

### 核心思想
```
传感器检测线位置 → 计算偏差 → PID控制 → 差速转向 → 修正路径
```

---

## 传感器配置

### 传感器布局
```
小车前方配置8个灰度传感器：

     车头朝向 ↑
     ┌─────────┐
     │    0    │
     │  1 2 3  │  ← 传感器编号（0-7）
     │  4 5 6  │
     │    7    │
     └─────────┘

传感器间距：等距排列，覆盖车头宽度
检测范围：10cm
视场角：22.5度（π/8）
```

### 传感器位置权重
```cpp
传感器编号：  0    1    2    3    4    5    6    7
位置权重：  -3.5 -2.5 -1.5 -0.5  0.5  1.5  2.5  3.5
            ←────────── 左                右 ──────────→
```

**权重含义**：
- **负值**：线在左侧，需要向左转
- **正值**：线在右侧，需要向右转
- **0**：线在中心，直行

---

## 核心算法流程

### 完整流程图
```
┌─────────────────┐
│ 1. 读取8路传感器 │
└────────┬────────┘
         ↓
┌─────────────────┐
│ 2. 计算加权位置  │
│   位置 = Σ(值×权重)/Σ值
└────────┬────────┘
         ↓
┌─────────────────┐
│ 3. 计算偏差error │
│   error = 位置   │
└────────┬────────┘
         ↓
┌─────────────────┐
│ 4. PID计算修正量 │
│   P = kp × error │
│   I = ki × Σerror│
│   D = kd × Δerror│
└────────┬────────┘
         ↓
┌─────────────────┐
│ 5. 差速驱动     │
│   左轮 = 速度-修正│
│   右轮 = 速度+修正│
└─────────────────┘
```

### 第1步：读取传感器数据
```cpp
// 8路传感器，从左到右编号0-7
// 每个传感器返回0.0-1.0的值
// 1.0 = 检测到线（黄色）
// 0.0 = 未检测到线（白色背景）

传感器值示例：
[0.1, 0.2, 0.8, 0.9, 0.7, 0.2, 0.1, 0.0]
           ↑    ↑    ↑
        线主要在中间偏左
```

### 第2步：计算加权位置
```cpp
float weightedSum = 0.0f;
float totalWeight = 0.0f;

for (int i = 0; i < 8; ++i) {
    float weight = sensors[i].value;      // 传感器值
    float position = i - 3.5f;            // 位置权重
    
    weightedSum += weight * position;     // 加权求和
    totalWeight += weight;                // 总权重
}

// 计算线的位置
float error = weightedSum / totalWeight;
```

**示例计算**：
```
传感器值：  [0.0, 0.1, 0.8, 0.9, 0.7, 0.2, 0.0, 0.0]
位置权重：  [-3.5, -2.5, -1.5, -0.5, 0.5, 1.5, 2.5, 3.5]

weightedSum = 0.0×(-3.5) + 0.1×(-2.5) + 0.8×(-1.5) + 0.9×(-0.5) 
            + 0.7×0.5 + 0.2×1.5 + 0.0×2.5 + 0.0×3.5
            = -1.3

totalWeight = 0.0 + 0.1 + 0.8 + 0.9 + 0.7 + 0.2 + 0.0 + 0.0 = 2.7

error = -1.3 / 2.7 = -0.48

结论：线在中心偏左0.48个单位
```

### 第3步：特殊情况处理
```cpp
if (totalWeight > 0.05f) {
    // 正常情况：检测到线
    error = weightedSum / totalWeight;
} else {
    // 异常情况：丢线了
    // 保持上次误差的一半，逐渐减速
    error = lastError * 0.5f;
}
```

**丢线处理策略**：
- 短暂丢线：保持上次方向，衰减误差
- 长时间丢线：逐渐停止

---

## PID控制详解

### PID三要素

#### 1. 比例项（P）- 主要修正
```cpp
float proportional = kp * error;
```

**作用**：根据当前偏差进行修正
- **偏差大** → 修正力度大 → 快速转向
- **偏差小** → 修正力度小 → 平稳行驶

**参数调节**：
- `kp = 8.0`（推荐值）
- 过大：震荡、左右摆动
- 过小：响应慢、跟线不准

#### 2. 积分项（I）- 消除稳态误差
```cpp
integral += error * dt;
integral = clamp(integral, -maxIntegral, maxIntegral);
float integralTerm = ki * integral;
```

**作用**：累积历史偏差，消除长期偏差
- 适合处理**系统偏差**（如车轮磨损）
- 防止**积分饱和**（限制累积值）

**参数调节**：
- `ki = 0.05`（推荐值）
- 过大：超调、震荡
- 过小：残余误差

#### 3. 微分项（D）- 提前预测
```cpp
float derivative = kd * (error - lastError) / dt;
```

**作用**：预测趋势，提前刹车
- 偏差**快速增大** → 增加修正
- 偏差**快速减小** → 减少修正
- 防止**超调**

**参数调节**：
- `kd = 2.0`（推荐值）
- 过大：对噪声敏感
- 过小：超调明显

### PID完整公式
```cpp
correction = kp × error + ki × Σerror + kd × Δerror
           = proportional + integralTerm + derivative

限制输出：
correction = clamp(correction, -maxOutput, maxOutput)
```

### 参数意义
```
kp = 8.0   : 比例增益，主要控制项
ki = 0.05  : 积分增益，消除稳态误差
kd = 2.0   : 微分增益，抑制超调
dt = 0.016 : 时间步长（60Hz）

maxIntegral = 50.0  : 积分限幅，防止积分饱和
maxOutput = 100.0   : 输出限幅，限制最大修正
```

---

## 动态速度调整

### 速度策略
```cpp
float baseSpeed = 40.0f;  // 默认速度

// 根据偏差动态调整
float errorMagnitude = abs(error);

if (errorMagnitude > 2.0f) {
    baseSpeed = 25.0f;     // 急转弯：减速62.5%
} else if (errorMagnitude > 1.0f) {
    baseSpeed = 35.0f;     // 缓弯：减速12.5%
}
// else: 直道保持40
```

### 速度分级
```
┌──────────────┬─────────┬─────────┐
│ 偏差范围     │ 速度    │ 场景    │
├──────────────┼─────────┼─────────┤
│ |error| ≤ 1  │ 40      │ 直道    │
│ 1 < |error| ≤ 2│ 35    │ 缓弯    │
│ |error| > 2  │ 25      │ 急弯    │
└──────────────┴─────────┴─────────┘
```

**优点**：
- ✅ 直道高速行驶
- ✅ 弯道自动减速
- ✅ 提高过弯稳定性

---

## 差速驱动

### 计算公式
```cpp
leftSpeed  = baseSpeed - correction;
rightSpeed = baseSpeed + correction;

// 限制在0-100范围
leftSpeed  = clamp(leftSpeed,  0.0, 100.0);
rightSpeed = clamp(rightSpeed, 0.0, 100.0);
```

### 转向原理
```
correction > 0（线在右侧）:
    左轮加速，右轮减速 → 向右转
    
correction < 0（线在左侧）:
    左轮减速，右轮加速 → 向左转
    
correction = 0（线在中央）:
    两轮同速 → 直行
```

### 转向示例
```
场景1：轻微右偏
  error = 0.5
  correction = 8.0×0.5 = 4.0
  leftSpeed  = 40 - 4 = 36
  rightSpeed = 40 + 4 = 44
  → 轻微右转

场景2：严重左偏
  error = -2.5
  correction = 8.0×(-2.5) = -20.0
  leftSpeed  = 40 - (-20) = 60
  rightSpeed = 40 + (-20) = 20
  → 大幅左转

场景3：居中
  error = 0.0
  correction = 0.0
  leftSpeed  = 40
  rightSpeed = 40
  → 直行
```

---

## 参数调优指南

### 基础参数（推荐）
```cpp
kp = 8.0     // 比例增益
ki = 0.05    // 积分增益
kd = 2.0     // 微分增益
baseSpeed = 40.0  // 基础速度
```

### 调优步骤

#### 第1步：调整Kp（比例）
```
1. 从kp=1开始
2. 逐步增大（1 → 2 → 4 → 8）
3. 观察：能否跟上线
4. 找到刚好开始震荡的值
5. 回退到震荡前的值
```

**现象对照**：
- kp太小：反应慢，跟不上弯道
- kp合适：稳定跟线，过弯流畅
- kp太大：左右摆动，震荡

#### 第2步：调整Kd（微分）
```
1. 保持kp不变
2. 从kd=0开始增加
3. 增大kd直到震荡消失
4. 通常kd = kp/4到kp/2
```

**作用**：
- 减少超调
- 抑制震荡
- 提高稳定性

#### 第3步：调整Ki（积分）
```
1. 保持kp、kd不变
2. 从ki=0开始
3. 慢慢增大（0.01 → 0.05 → 0.1）
4. 观察是否有残余偏差
```

**注意**：
- ki不宜过大（< 0.1）
- 设置积分限幅避免饱和

#### 第4步：调整速度
```
1. PID参数固定后
2. 调整baseSpeed
3. 找到速度与稳定性的平衡
```

### 不同赛道参数

#### 直线/缓弯赛道
```cpp
kp = 8.0
ki = 0.05
kd = 2.0
baseSpeed = 40-50
```

#### 急弯赛道
```cpp
kp = 10.0
ki = 0.1
kd = 3.0
baseSpeed = 25-35
```

#### 综合赛道
```cpp
kp = 8.0
ki = 0.05
kd = 2.0
baseSpeed = 30-40  // 动态调整
```

---

## 代码实现

### 完整算法代码
```cpp
MotorControl ControlAlgorithm::lineFollowAdvanced(
    const QVector<SensorData>& sensors, 
    const PIDParams& params)
{
    // ====== 第1步：计算加权位置 ======
    float weightedSum = 0.0f;
    float totalWeight = 0.0f;
    
    for (int i = 0; i < 8; ++i) {
        float weight = sensors[i].value;
        float position = i - 3.5f;
        
        weightedSum += weight * position;
        totalWeight += weight;
    }
    
    // ====== 第2步：计算偏差 ======
    float error = 0.0f;
    if (totalWeight > 0.05f) {
        error = weightedSum / totalWeight;
    } else {
        error = m_lastError * 0.5f; // 丢线处理
    }
    
    // ====== 第3步：动态速度调整 ======
    float baseSpeed = 40.0f;
    float errorMagnitude = abs(error);
    
    if (errorMagnitude > 2.0f) {
        baseSpeed = 25.0f;  // 急弯减速
    } else if (errorMagnitude > 1.0f) {
        baseSpeed = 35.0f;  // 缓弯减速
    }
    
    // ====== 第4步：PID控制 ======
    float dt = 0.016f;  // 60Hz
    
    // P项
    float proportional = params.kp * error;
    
    // I项
    m_integral += error * dt;
    m_integral = clamp(m_integral, -params.maxIntegral, params.maxIntegral);
    float integralTerm = params.ki * m_integral;
    
    // D项
    float derivative = params.kd * (error - m_lastError) / dt;
    m_lastError = error;
    
    // 总修正量
    float correction = proportional + integralTerm + derivative;
    correction = clamp(correction, -params.maxOutput, params.maxOutput);
    
    // ====== 第5步：差速驱动 ======
    float leftSpeed = baseSpeed - correction;
    float rightSpeed = baseSpeed + correction;
    
    leftSpeed = clamp(leftSpeed, 0.0f, 100.0f);
    rightSpeed = clamp(rightSpeed, 0.0f, 100.0f);
    
    return MotorControl(leftSpeed, rightSpeed);
}
```

### 关键数据结构
```cpp
// PID参数
struct PIDParams {
    float kp;           // 比例增益
    float ki;           // 积分增益
    float kd;           // 微分增益
    float maxIntegral;  // 积分限幅
    float maxOutput;    // 输出限幅
};

// 传感器数据
struct SensorData {
    int sensorId;       // 传感器ID
    float value;        // 传感器值（0-1）
    bool active;        // 是否激活
    QPointF position;   // 位置
    float angle;        // 角度
};

// 电机控制
struct MotorControl {
    float leftSpeed;    // 左轮速度
    float rightSpeed;   // 右轮速度
};
```

---

## 常见问题

### Q1：小车震荡怎么办？
**原因**：Kp太大或Kd太小
**解决**：
1. 降低kp值（8.0 → 6.0）
2. 增大kd值（2.0 → 3.0）

### Q2：小车跟不上弯道？
**原因**：Kp太小或速度太快
**解决**：
1. 增大kp值（8.0 → 10.0）
2. 降低baseSpeed（40 → 30）

### Q3：小车有固定偏差？
**原因**：Ki太小或为0
**解决**：
1. 增大ki值（0.05 → 0.1）
2. 检查传感器是否对称

### Q4：直道上左右摆动？
**原因**：Kd太小，超调严重
**解决**：
1. 增大kd值（2.0 → 3.0）
2. 适当降低kp

### Q5：弯道冲出去？
**原因**：速度太快
**解决**：
1. 降低baseSpeed
2. 增强动态减速（errorMagnitude阈值调低）

---

## 算法优化建议

### 1. 传感器优化
- 增加传感器数量（8路→12路）
- 优化传感器间距
- 调整检测范围

### 2. PID优化
- 自适应PID（根据速度调整参数）
- 前馈控制（预测弯道）
- 模糊PID（智能调参）

### 3. 速度优化
- 更细粒度的速度分级
- 基于曲率的速度规划
- 加速度限制（平滑启停）

### 4. 鲁棒性优化
- 更好的丢线处理
- 异常检测与恢复
- 多传感器融合

---

## 总结

### 算法特点
✅ **简单有效** - PID控制成熟可靠
✅ **参数可调** - 适应不同赛道
✅ **性能优秀** - 能完成各种赛道
✅ **实时性好** - 60Hz控制频率

### 核心要点
1. **加权平均**计算线位置
2. **PID控制**实时修正偏差
3. **动态速度**适应不同路况
4. **差速驱动**实现精确转向

### 实测效果
- ✅ 直线赛道：稳定高速（40-50）
- ✅ 操场赛道：流畅过弯（35-40）
- ✅ 综合赛道：适应性强（30-40）
- ✅ 急弯赛道：安全可靠（25-30）

---

**文档版本**：v1.0  
**更新日期**：2025-10-30  
**适用版本**：CarSimulator v1.0

---

## 附录：快速参考

### 默认PID参数
```cpp
Kp = 8.0
Ki = 0.05
Kd = 2.0
maxIntegral = 50.0
maxOutput = 100.0
dt = 0.016 (60Hz)
baseSpeed = 40.0
```

### 调参口诀
```
Kp定大局，响应快慢
Kd抑震荡，平稳过渡
Ki消偏差，稳态精准
```

### 调试技巧
1. 先调P，后调D，最后调I
2. 从小到大，逐步增加
3. 观察现象，及时调整
4. 记录参数，对比效果

