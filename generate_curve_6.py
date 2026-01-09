#!/usr/bin/env python3
"""
Generate ATS26 Curve 6 data points
"""
import math

def generate_curve6():
    points = []
    t = 0.0
    dt = 0.01
    
    # 1. 潮气呼吸 (0 - 11s) - 先呼气（正流速）
    while t <= 11.0:
        flow = 0.5 * math.sin(math.pi * t)
        points.append((t, flow))
        t += dt
    
    # 2. 深吸气 (11.0s - 12.30s) - 使用正弦波形成平滑曲线
    deep_start = 11.0
    deep_end = 12.30
    peak_inhale_flow = -1.4
    
    while t <= deep_end:
        progress = (t - deep_start) / (deep_end - deep_start)
        flow = peak_inhale_flow * math.sin(math.pi * progress)
        points.append((t, flow))
        t += dt
    
    # 3. 等待 (12.30 -> 12.55)
    blast_start_time = 12.55
    while t < blast_start_time:
        points.append((t, 0.0))
        t += dt
    
    # 4. 爆发呼气 (PEF=3.088, Tau=0.355)
    pef = 3.088
    tau = 0.355
    rise_time = 0.0455
    hold_time = 0.20
    blast_end_time = 17.0
    
    while t <= blast_end_time:
        t_blast = t - blast_start_time
        
        if t_blast <= rise_time:
            flow = pef * (t_blast / rise_time)
        elif t_blast <= (rise_time + hold_time):
            flow = pef
        else:
            decay_time = t_blast - (rise_time + hold_time)
            flow = pef * math.exp(-decay_time / tau)
        
        points.append((t, flow))
        t += dt
    
    # 最后归零
    points.append((t, 0.0))
    
    return points

if __name__ == "__main__":
    points = generate_curve6()
    
    print(f"Curve 6 数据点总数: {len(points)}")
    print(f"时间范围: {points[0][0]:.2f}s - {points[-1][0]:.2f}s")
    print()
    
    # 输出关键阶段的数据
    print("=" * 60)
    print("关键时间点数据:")
    print("=" * 60)
    
    key_times = [0.0, 0.5, 1.0, 5.0, 10.0, 11.0, 11.5, 12.0, 12.28, 12.30, 
                 12.55, 12.60, 12.70, 12.80, 13.0, 14.0, 15.0, 16.0, 17.0]
    
    for kt in key_times:
        for i, (t, flow) in enumerate(points):
            if abs(t - kt) < 0.005:
                print(f"t={t:7.2f}s  flow={flow:8.4f} L/s")
                break
    
    print()
    print("=" * 60)
    print("完整数据 (每隔 50 点显示一次):")
    print("=" * 60)
    
    for i, (t, flow) in enumerate(points):
        if i % 50 == 0:
            print(f"[{i:4d}] t={t:7.2f}s  flow={flow:8.4f} L/s")
    
    # 输出最后几个点
    print()
    print("最后 10 个点:")
    for t, flow in points[-10:]:
        print(f"t={t:7.2f}s  flow={flow:8.4f} L/s")
