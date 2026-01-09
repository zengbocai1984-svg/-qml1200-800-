
import json
import math
import os

JSON_PATH = '/home/zengbocai/Desktop/Pulmonary/ats26_hardcoded_curves.json'

def generate_curve_7_data():
    points = []
    t = 0.0
    dt = 0.01
    PI = 3.1415926535
    while t <= 11.0001:
        flow = 0.5 * math.sin(PI * t)
        points.append({"time": round(t, 3), "flow": round(flow, 6)})
        t += dt
    deep_start = 11.0
    deep_end = 12.30
    peak_inhale_flow = -1.8 
    while t <= deep_end + 0.0001:
        progress = (t - deep_start) / (deep_end - deep_start)
        flow = peak_inhale_flow * math.sin(PI * progress)
        points.append({"time": round(t, 3), "flow": round(flow, 6)})
        t += dt
    blast_start_time = 12.55
    while t < blast_start_time - 0.0001:
        points.append({"time": round(t, 3), "flow": 0.0})
        t += dt
    pef = 2.506
    decay = 2.7877
    tau = 1.0 / decay
    rise_time = 0.1486
    hold_time = 0.20
    blast_end_time = 17.0
    while t <= blast_end_time + 0.0001:
        t_blast = t - blast_start_time
        flow = 0.0
        if t_blast <= rise_time:
             flow = pef * (t_blast / rise_time)
        elif t_blast <= (rise_time + hold_time):
             flow = pef
        else:
             decay_time = t_blast - (rise_time + hold_time)
             flow = pef * math.exp(-decay_time / tau)
        points.append({"time": round(t, 3), "flow": round(flow, 6)})
        t += dt
    return points

def generate_curve_8_data():
    points = []
    t = 0.0
    dt = 0.01
    PI = 3.1415926535
    while t <= 11.0001:
        flow = 0.5 * math.sin(PI * t)
        points.append({"time": round(t, 3), "flow": round(flow, 6)})
        t += dt
    deep_start = 11.0
    deep_end = 12.30
    peak_inhale_flow = -1.6  
    while t <= deep_end + 0.0001:
        progress = (t - deep_start) / (deep_end - deep_start)
        flow = peak_inhale_flow * math.sin(PI * progress)
        points.append({"time": round(t, 3), "flow": round(flow, 6)})
        t += dt
    blast_start_time = 12.55
    while t < blast_start_time - 0.0001:
        points.append({"time": round(t, 3), "flow": 0.0})
        t += dt
    pef = 2.319
    decay = 2.3043
    tau = 1.0 / decay
    rise_time = 0.054  
    hold_time = 0.20
    blast_end_time = 17.0
    while t <= blast_end_time + 0.0001:
        t_blast = t - blast_start_time
        flow = 0.0
        if t_blast <= rise_time:
             flow = pef * (t_blast / rise_time)
        elif t_blast <= (rise_time + hold_time):
             flow = pef
        else:
             decay_time = t_blast - (rise_time + hold_time)
             flow = pef * math.exp(-decay_time / tau)
        points.append({"time": round(t, 3), "flow": round(flow, 6)})
        t += dt
    return points

def generate_curve_9_data():
    points = []
    t = 0.0
    dt = 0.01
    PI = 3.1415926535
    while t <= 11.0001:
        flow = 0.5 * math.sin(PI * t)
        points.append({"time": round(t, 3), "flow": round(flow, 6)})
        t += dt
    deep_start = 11.0
    deep_end = 12.30
    peak_inhale_flow = -2.2 
    while t <= deep_end + 0.0001:
        progress = (t - deep_start) / (deep_end - deep_start)
        flow = peak_inhale_flow * math.sin(PI * progress)
        points.append({"time": round(t, 3), "flow": round(flow, 6)})
        t += dt
    blast_start_time = 12.55
    while t < blast_start_time - 0.0001:
        points.append({"time": round(t, 3), "flow": 0.0})
        t += dt
    pef = 5.259
    decay = 2.3188
    tau = 1.0 / decay
    rise_time = 0.0724 
    hold_time = 0.20
    blast_end_time = 17.0
    while t <= blast_end_time + 0.0001:
        t_blast = t - blast_start_time
        flow = 0.0
        if t_blast <= rise_time:
             flow = pef * (t_blast / rise_time)
        elif t_blast <= (rise_time + hold_time):
             flow = pef
        else:
             decay_time = t_blast - (rise_time + hold_time)
             flow = pef * math.exp(-decay_time / tau)
        points.append({"time": round(t, 3), "flow": round(flow, 6)})
        t += dt
    return points

def generate_curve_10_data():
    points = []
    t = 0.0
    dt = 0.01
    PI = 3.1415926535
    while t <= 11.0001:
        flow = 0.5 * math.sin(PI * t)
        points.append({"time": round(t, 3), "flow": round(flow, 6)})
        t += dt
    deep_start = 11.0
    deep_end = 12.30
    peak_inhale_flow = -2.0
    while t <= deep_end + 0.0001:
        progress = (t - deep_start) / (deep_end - deep_start)
        flow = peak_inhale_flow * math.sin(PI * progress)
        points.append({"time": round(t, 3), "flow": round(flow, 6)})
        t += dt
    blast_start_time = 12.55
    while t < blast_start_time - 0.0001:
        points.append({"time": round(t, 3), "flow": 0.0})
        t += dt
    pef = 4.732
    decay = 2.2028
    tau = 1.0 / decay
    rise_time = 0.0601 
    hold_time = 0.20
    blast_end_time = 17.0
    while t <= blast_end_time + 0.0001:
        t_blast = t - blast_start_time
        flow = 0.0
        if t_blast <= rise_time:
             flow = pef * (t_blast / rise_time)
        elif t_blast <= (rise_time + hold_time):
             flow = pef
        else:
             decay_time = t_blast - (rise_time + hold_time)
             flow = pef * math.exp(-decay_time / tau)
        points.append({"time": round(t, 3), "flow": round(flow, 6)})
        t += dt
    return points

def generate_curve_11_data():
    points = []
    t = 0.0
    dt = 0.01
    PI = 3.1415926535
    while t <= 11.0001:
        flow = 0.5 * math.sin(PI * t)
        points.append({"time": round(t, 3), "flow": round(flow, 6)})
        t += dt
    deep_start = 11.0
    deep_end = 12.30
    peak_inhale_flow = -2.3
    while t <= deep_end + 0.0001:
        progress = (t - deep_start) / (deep_end - deep_start)
        flow = peak_inhale_flow * math.sin(PI * progress)
        points.append({"time": round(t, 3), "flow": round(flow, 6)})
        t += dt
    blast_start_time = 12.55
    while t < blast_start_time - 0.0001:
        points.append({"time": round(t, 3), "flow": 0.0})
        t += dt
    pef = 6.857
    decay = 3.8608
    tau = 1.0 / decay
    rise_time = 0.102  
    hold_time = 0.20
    blast_end_time = 17.0
    while t <= blast_end_time + 0.0001:
        t_blast = t - blast_start_time
        flow = 0.0
        if t_blast <= rise_time:
             flow = pef * (t_blast / rise_time)
        elif t_blast <= (rise_time + hold_time):
             flow = pef
        else:
             decay_time = t_blast - (rise_time + hold_time)
             flow = pef * math.exp(-decay_time / tau)
        points.append({"time": round(t, 3), "flow": round(flow, 6)})
        t += dt
    return points

def generate_curve_12_data():
    points = []
    t = 0.0
    dt = 0.01
    PI = 3.1415926535
    while t <= 11.0001:
        flow = 0.5 * math.sin(PI * t)
        points.append({"time": round(t, 3), "flow": round(flow, 6)})
        t += dt
    deep_start = 11.0
    deep_end = 12.30
    peak_inhale_flow = -2.3
    while t <= deep_end + 0.0001:
        progress = (t - deep_start) / (deep_end - deep_start)
        flow = peak_inhale_flow * math.sin(PI * progress)
        points.append({"time": round(t, 3), "flow": round(flow, 6)})
        t += dt
    blast_start_time = 12.55
    while t < blast_start_time - 0.0001:
        points.append({"time": round(t, 3), "flow": 0.0})
        t += dt
    pef = 8.877
    decay = 6.2738
    tau = 1.0 / decay
    rise_time = 0.0708 
    hold_time = 0.20
    blast_end_time = 17.0
    while t <= blast_end_time + 0.0001:
        t_blast = t - blast_start_time
        flow = 0.0
        if t_blast <= rise_time:
             flow = pef * (t_blast / rise_time)
        elif t_blast <= (rise_time + hold_time):
             flow = pef
        else:
             decay_time = t_blast - (rise_time + hold_time)
             flow = pef * math.exp(-decay_time / tau)
        points.append({"time": round(t, 3), "flow": round(flow, 6)})
        t += dt
    return points

def generate_curve_13_data():
    points = []
    t = 0.0
    dt = 0.01
    PI = 3.1415926535
    while t <= 11.0001:
        flow = 0.5 * math.sin(PI * t)
        points.append({"time": round(t, 3), "flow": round(flow, 6)})
        t += dt
    deep_start = 11.0
    deep_end = 12.30
    peak_inhale_flow = -2.0
    while t <= deep_end + 0.0001:
        progress = (t - deep_start) / (deep_end - deep_start)
        flow = peak_inhale_flow * math.sin(PI * progress)
        points.append({"time": round(t, 3), "flow": round(flow, 6)})
        t += dt
    blast_start_time = 12.55
    while t < blast_start_time - 0.0001:
        points.append({"time": round(t, 3), "flow": 0.0})
        t += dt
    pef = 7.957
    decay = 6.7865
    tau = 1.0 / decay
    rise_time = 0.0758 
    hold_time = 0.20
    blast_end_time = 17.0
    while t <= blast_end_time + 0.0001:
        t_blast = t - blast_start_time
        flow = 0.0
        if t_blast <= rise_time:
             flow = pef * (t_blast / rise_time)
        elif t_blast <= (rise_time + hold_time):
             flow = pef
        else:
             decay_time = t_blast - (rise_time + hold_time)
             flow = pef * math.exp(-decay_time / tau)
        points.append({"time": round(t, 3), "flow": round(flow, 6)})
        t += dt
    return points

def generate_curve_14_data():
    points = []
    t = 0.0
    dt = 0.01
    PI = 3.1415926535
    while t <= 11.0001:
        flow = 0.5 * math.sin(PI * t)
        points.append({"time": round(t, 3), "flow": round(flow, 6)})
        t += dt
    deep_start = 11.0
    deep_end = 12.30
    peak_inhale_flow = -2.0
    while t <= deep_end + 0.0001:
        progress = (t - deep_start) / (deep_end - deep_start)
        flow = peak_inhale_flow * math.sin(PI * progress)
        points.append({"time": round(t, 3), "flow": round(flow, 6)})
        t += dt
    blast_start_time = 12.55
    while t < blast_start_time - 0.0001:
        points.append({"time": round(t, 3), "flow": 0.0})
        t += dt
        
    pef = 3.821
    decay = 1.3762
    tau = 1.0 / decay
    rise_time = 0.1565  
    hold_time = 0.20
    blast_end_time = 18.0
    
    while t <= blast_end_time + 0.0001:
        t_blast = t - blast_start_time
        flow = 0.0
        if t_blast <= rise_time:
             flow = pef * (t_blast / rise_time)
        elif t_blast <= (rise_time + hold_time):
             flow = pef
        else:
             decay_time = t_blast - (rise_time + hold_time)
             flow = pef * math.exp(-decay_time / tau)
        points.append({"time": round(t, 3), "flow": round(flow, 6)})
        t += dt
    return points

def generate_curve_15_data():
    points = []
    t = 0.0
    dt = 0.01
    PI = 3.1415926535
    while t <= 11.0001:
        flow = 0.5 * math.sin(PI * t)
        points.append({"time": round(t, 3), "flow": round(flow, 6)})
        t += dt
    deep_start = 11.0
    deep_end = 12.30
    peak_inhale_flow = -2.5
    while t <= deep_end + 0.0001:
        progress = (t - deep_start) / (deep_end - deep_start)
        flow = peak_inhale_flow * math.sin(PI * progress)
        points.append({"time": round(t, 3), "flow": round(flow, 6)})
        t += dt
    blast_start_time = 12.55
    while t < blast_start_time - 0.0001:
        points.append({"time": round(t, 3), "flow": 0.0})
        t += dt
    
    pef = 7.956
    decay = 3.1261
    tau = 1.0 / decay
    rise_time = 0.2185 
    hold_time = 0.20
    blast_end_time = 18.0
    
    while t <= blast_end_time + 0.0001:
        t_blast = t - blast_start_time
        flow = 0.0
        if t_blast <= rise_time:
             flow = pef * (t_blast / rise_time)
        elif t_blast <= (rise_time + hold_time):
             flow = pef
        else:
             decay_time = t_blast - (rise_time + hold_time)
             flow = pef * math.exp(-decay_time / tau)
        points.append({"time": round(t, 3), "flow": round(flow, 6)})
        t += dt
    return points

def generate_curve_16_data():
    points = []
    t = 0.0
    dt = 0.01
    PI = 3.1415926535
    while t <= 11.0001:
        flow = 0.5 * math.sin(PI * t)
        points.append({"time": round(t, 3), "flow": round(flow, 6)})
        t += dt
    deep_start = 11.0
    deep_end = 12.30
    peak_inhale_flow = -2.0
    while t <= deep_end + 0.0001:
        progress = (t - deep_start) / (deep_end - deep_start)
        flow = peak_inhale_flow * math.sin(PI * progress)
        points.append({"time": round(t, 3), "flow": round(flow, 6)})
        t += dt
    blast_start_time = 12.55
    while t < blast_start_time - 0.0001:
        points.append({"time": round(t, 3), "flow": 0.0})
        t += dt
    
    pef = 5.246
    decay = 2.3236
    tau = 1.0 / decay
    rise_time = 0.0956 
    hold_time = 0.20
    blast_end_time = 18.0
    
    while t <= blast_end_time + 0.0001:
        t_blast = t - blast_start_time
        flow = 0.0
        if t_blast <= rise_time:
             flow = pef * (t_blast / rise_time)
        elif t_blast <= (rise_time + hold_time):
             flow = pef
        else:
             decay_time = t_blast - (rise_time + hold_time)
             flow = pef * math.exp(-decay_time / tau)
        points.append({"time": round(t, 3), "flow": round(flow, 6)})
        t += dt
    return points

def generate_curve_17_data():
    points = []
    t = 0.0
    dt = 0.01
    PI = 3.1415926535
    while t <= 11.0001:
        flow = 0.5 * math.sin(PI * t)
        points.append({"time": round(t, 3), "flow": round(flow, 6)})
        t += dt
    deep_start = 11.0
    deep_end = 12.30
    peak_inhale_flow = -2.3
    while t <= deep_end + 0.0001:
        progress = (t - deep_start) / (deep_end - deep_start)
        flow = peak_inhale_flow * math.sin(PI * progress)
        points.append({"time": round(t, 3), "flow": round(flow, 6)})
        t += dt
    blast_start_time = 12.55
    while t < blast_start_time - 0.0001:
        points.append({"time": round(t, 3), "flow": 0.0})
        t += dt
    
    pef = 5.842
    decay = 2.2560
    tau = 1.0 / decay
    rise_time = 0.2066 
    hold_time = 0.20
    blast_end_time = 18.0
    
    while t <= blast_end_time + 0.0001:
        t_blast = t - blast_start_time
        flow = 0.0
        if t_blast <= rise_time:
             flow = pef * (t_blast / rise_time)
        elif t_blast <= (rise_time + hold_time):
             flow = pef
        else:
             decay_time = t_blast - (rise_time + hold_time)
             flow = pef * math.exp(-decay_time / tau)
        points.append({"time": round(t, 3), "flow": round(flow, 6)})
        t += dt
    return points

def generate_curve_18_data():
    points = []
    t = 0.0
    dt = 0.01
    PI = 3.1415926535
    while t <= 11.0001:
        flow = 0.5 * math.sin(PI * t)
        points.append({"time": round(t, 3), "flow": round(flow, 6)})
        t += dt
    deep_start = 11.0
    deep_end = 12.30
    peak_inhale_flow = -4.0
    while t <= deep_end + 0.0001:
        progress = (t - deep_start) / (deep_end - deep_start)
        flow = peak_inhale_flow * math.sin(PI * progress)
        points.append({"time": round(t, 3), "flow": round(flow, 6)})
        t += dt
    blast_start_time = 12.55
    while t < blast_start_time - 0.0001:
        points.append({"time": round(t, 3), "flow": 0.0})
        t += dt
    
    pef = 8.591
    decay = 1.9635
    tau = 1.0 / decay
    rise_time = 0.1664 
    hold_time = 0.20
    blast_end_time = 18.0
    
    while t <= blast_end_time + 0.0001:
        t_blast = t - blast_start_time
        flow = 0.0
        if t_blast <= rise_time:
             flow = pef * (t_blast / rise_time)
        elif t_blast <= (rise_time + hold_time):
             flow = pef
        else:
             decay_time = t_blast - (rise_time + hold_time)
             flow = pef * math.exp(-decay_time / tau)
        points.append({"time": round(t, 3), "flow": round(flow, 6)})
        t += dt
    return points

def generate_curve_19_data():
    points = []
    t = 0.0
    dt = 0.01
    PI = 3.1415926535
    while t <= 11.0001:
        flow = 0.5 * math.sin(PI * t)
        points.append({"time": round(t, 3), "flow": round(flow, 6)})
        t += dt
    deep_start = 11.0
    deep_end = 12.30
    peak_inhale_flow = -2.5
    while t <= deep_end + 0.0001:
        progress = (t - deep_start) / (deep_end - deep_start)
        flow = peak_inhale_flow * math.sin(PI * progress)
        points.append({"time": round(t, 3), "flow": round(flow, 6)})
        t += dt
    blast_start_time = 12.55
    while t < blast_start_time - 0.0001:
        points.append({"time": round(t, 3), "flow": 0.0})
        t += dt
    
    # ATS26-19: PEF = 6.953 L/s, Decay = 2.2946, RiseTime = 77.3 ms
    pef = 6.953
    decay = 2.2946
    tau = 1.0 / decay
    rise_time = 0.0966  # Approx 77.3ms * 1.25
    hold_time = 0.20
    blast_end_time = 18.0
    
    while t <= blast_end_time + 0.0001:
        t_blast = t - blast_start_time
        flow = 0.0
        if t_blast <= rise_time:
             flow = pef * (t_blast / rise_time)
        elif t_blast <= (rise_time + hold_time):
             flow = pef
        else:
             decay_time = t_blast - (rise_time + hold_time)
             flow = pef * math.exp(-decay_time / tau)
        points.append({"time": round(t, 3), "flow": round(flow, 6)})
        t += dt
    return points

def generate_curve_20_data():
    points = []
    t = 0.0
    dt = 0.01
    PI = 3.1415926535
    while t <= 11.0001:
        flow = 0.5 * math.sin(PI * t)
        points.append({"time": round(t, 3), "flow": round(flow, 6)})
        t += dt
    deep_start = 11.0
    deep_end = 12.30
    peak_inhale_flow = -4.2
    while t <= deep_end + 0.0001:
        progress = (t - deep_start) / (deep_end - deep_start)
        flow = peak_inhale_flow * math.sin(PI * progress)
        points.append({"time": round(t, 3), "flow": round(flow, 6)})
        t += dt
    blast_start_time = 12.55
    while t < blast_start_time - 0.0001:
        points.append({"time": round(t, 3), "flow": 0.0})
        t += dt
    
    # ATS26-20: PEF = 7.429 L/s, Decay = 1.1949, RiseTime = 121.2 ms
    pef = 7.429
    decay = 1.1949
    tau = 1.0 / decay
    rise_time = 0.1515  # Approx 121.2ms * 1.25
    hold_time = 0.20
    blast_end_time = 18.0
    
    while t <= blast_end_time + 0.0001:
        t_blast = t - blast_start_time
        flow = 0.0
        if t_blast <= rise_time:
             flow = pef * (t_blast / rise_time)
        elif t_blast <= (rise_time + hold_time):
             flow = pef
        else:
             decay_time = t_blast - (rise_time + hold_time)
             flow = pef * math.exp(-decay_time / tau)
        points.append({"time": round(t, 3), "flow": round(flow, 6)})
        t += dt
    return points

def generate_curve_21_data():
    points = []
    t = 0.0
    dt = 0.01
    PI = 3.1415926535
    while t <= 11.0001:
        flow = 0.5 * math.sin(PI * t)
        points.append({"time": round(t, 3), "flow": round(flow, 6)})
        t += dt
    deep_start = 11.0
    deep_end = 12.30
    peak_inhale_flow = -1.6
    while t <= deep_end + 0.0001:
        progress = (t - deep_start) / (deep_end - deep_start)
        flow = peak_inhale_flow * math.sin(PI * progress)
        points.append({"time": round(t, 3), "flow": round(flow, 6)})
        t += dt
    blast_start_time = 12.55
    while t < blast_start_time - 0.0001:
        points.append({"time": round(t, 3), "flow": 0.0})
        t += dt
    
    # ATS26-21: PEF = 3.967 L/s, Decay = 5.0983, RiseTime = 130.6 ms
    pef = 3.967
    decay = 5.0983
    tau = 1.0 / decay
    rise_time = 0.1633  # Approx 130.6ms * 1.25
    hold_time = 0.20
    blast_end_time = 18.0
    
    while t <= blast_end_time + 0.0001:
        t_blast = t - blast_start_time
        flow = 0.0
        if t_blast <= rise_time:
             flow = pef * (t_blast / rise_time)
        elif t_blast <= (rise_time + hold_time):
             flow = pef
        else:
             decay_time = t_blast - (rise_time + hold_time)
             flow = pef * math.exp(-decay_time / tau)
        points.append({"time": round(t, 3), "flow": round(flow, 6)})
        t += dt
    return points

def generate_curve_22_data():
    points = []
    t = 0.0
    dt = 0.01
    PI = 3.1415926535
    while t <= 11.0001:
        flow = 0.5 * math.sin(PI * t)
        points.append({"time": round(t, 3), "flow": round(flow, 6)})
        t += dt
    deep_start = 11.0
    deep_end = 12.30
    peak_inhale_flow = -1.9
    while t <= deep_end + 0.0001:
        progress = (t - deep_start) / (deep_end - deep_start)
        flow = peak_inhale_flow * math.sin(PI * progress)
        points.append({"time": round(t, 3), "flow": round(flow, 6)})
        t += dt
    blast_start_time = 12.55
    while t < blast_start_time - 0.0001:
        points.append({"time": round(t, 3), "flow": 0.0})
        t += dt
    
    # ATS26-22: PEF = 3.376 L/s, Decay = 2.5315, RiseTime = 184.2 ms
    pef = 3.376
    decay = 2.5315
    tau = 1.0 / decay
    rise_time = 0.2303  # Approx 184.2ms * 1.25
    hold_time = 0.20
    blast_end_time = 18.0
    
    while t <= blast_end_time + 0.0001:
        t_blast = t - blast_start_time
        flow = 0.0
        if t_blast <= rise_time:
             flow = pef * (t_blast / rise_time)
        elif t_blast <= (rise_time + hold_time):
             flow = pef
        else:
             decay_time = t_blast - (rise_time + hold_time)
             flow = pef * math.exp(-decay_time / tau)
        points.append({"time": round(t, 3), "flow": round(flow, 6)})
        t += dt
    return points

def generate_curve_23_data():
    points = []
    t = 0.0
    dt = 0.01
    PI = 3.1415926535
    while t <= 11.0001:
        flow = 0.5 * math.sin(PI * t)
        points.append({"time": round(t, 3), "flow": round(flow, 6)})
        t += dt
    deep_start = 11.0
    deep_end = 12.30
    peak_inhale_flow = -2.8
    while t <= deep_end + 0.0001:
        progress = (t - deep_start) / (deep_end - deep_start)
        flow = peak_inhale_flow * math.sin(PI * progress)
        points.append({"time": round(t, 3), "flow": round(flow, 6)})
        t += dt
    blast_start_time = 12.55
    while t < blast_start_time - 0.0001:
        points.append({"time": round(t, 3), "flow": 0.0})
        t += dt
    
    # ATS26-23: PEF = 8.131 L/s, Decay = 2.3720, RiseTime = 85.3 ms
    pef = 8.131
    decay = 2.3720
    tau = 1.0 / decay
    rise_time = 0.1066  # Approx 85.3ms * 1.25
    hold_time = 0.20
    blast_end_time = 18.0
    
    while t <= blast_end_time + 0.0001:
        t_blast = t - blast_start_time
        flow = 0.0
        if t_blast <= rise_time:
             flow = pef * (t_blast / rise_time)
        elif t_blast <= (rise_time + hold_time):
             flow = pef
        else:
             decay_time = t_blast - (rise_time + hold_time)
             flow = pef * math.exp(-decay_time / tau)
        points.append({"time": round(t, 3), "flow": round(flow, 6)})
        t += dt
    return points

def generate_curve_24_data():
    points = []
    t = 0.0
    dt = 0.01
    PI = 3.1415926535
    while t <= 11.0001:
        flow = 0.5 * math.sin(PI * t)
        points.append({"time": round(t, 3), "flow": round(flow, 6)})
        t += dt
    deep_start = 11.0
    deep_end = 12.30
    peak_inhale_flow = -2.0
    while t <= deep_end + 0.0001:
        progress = (t - deep_start) / (deep_end - deep_start)
        flow = peak_inhale_flow * math.sin(PI * progress)
        points.append({"time": round(t, 3), "flow": round(flow, 6)})
        t += dt
    blast_start_time = 12.55
    while t < blast_start_time - 0.0001:
        points.append({"time": round(t, 3), "flow": 0.0})
        t += dt
    
    # ATS26-24: PEF = 4.149 L/s, Decay = 2.0964, RiseTime = 50.4 ms
    pef = 4.149
    decay = 2.0964
    tau = 1.0 / decay
    rise_time = 0.0630  # Approx 50.4ms * 1.25
    hold_time = 0.20
    blast_end_time = 18.0
    
    while t <= blast_end_time + 0.0001:
        t_blast = t - blast_start_time
        flow = 0.0
        if t_blast <= rise_time:
             flow = pef * (t_blast / rise_time)
        elif t_blast <= (rise_time + hold_time):
             flow = pef
        else:
             decay_time = t_blast - (rise_time + hold_time)
             flow = pef * math.exp(-decay_time / tau)
        points.append({"time": round(t, 3), "flow": round(flow, 6)})
        t += dt
    return points

def generate_curve_25_data():
    points = []
    t = 0.0
    dt = 0.01
    PI = 3.1415926535
    while t <= 11.0001:
        flow = 0.5 * math.sin(PI * t)
        points.append({"time": round(t, 3), "flow": round(flow, 6)})
        t += dt
    deep_start = 11.0
    deep_end = 12.30
    peak_inhale_flow = -5.0
    while t <= deep_end + 0.0001:
        progress = (t - deep_start) / (deep_end - deep_start)
        flow = peak_inhale_flow * math.sin(PI * progress)
        points.append({"time": round(t, 3), "flow": round(flow, 6)})
        t += dt
    blast_start_time = 12.55
    while t < blast_start_time - 0.0001:
        points.append({"time": round(t, 3), "flow": 0.0})
        t += dt
    
    # ATS26-25: PEF = 14.194 L/s, Decay = 2.3309, RiseTime = 59.0 ms
    pef = 14.194
    decay = 2.3309
    tau = 1.0 / decay
    rise_time = 0.0738  # Approx 59.0ms * 1.25
    hold_time = 0.20
    blast_end_time = 18.0
    
    while t <= blast_end_time + 0.0001:
        t_blast = t - blast_start_time
        flow = 0.0
        if t_blast <= rise_time:
             flow = pef * (t_blast / rise_time)
        elif t_blast <= (rise_time + hold_time):
             flow = pef
        else:
             decay_time = t_blast - (rise_time + hold_time)
             flow = pef * math.exp(-decay_time / tau)
        points.append({"time": round(t, 3), "flow": round(flow, 6)})
        t += dt
    return points

def generate_curve_26_data():
    points = []
    t = 0.0
    dt = 0.01
    PI = 3.1415926535
    while t <= 11.0001:
        flow = 0.5 * math.sin(PI * t)
        points.append({"time": round(t, 3), "flow": round(flow, 6)})
        t += dt
    deep_start = 11.0
    deep_end = 12.30
    peak_inhale_flow = -4.0
    while t <= deep_end + 0.0001:
        progress = (t - deep_start) / (deep_end - deep_start)
        flow = peak_inhale_flow * math.sin(PI * progress)
        points.append({"time": round(t, 3), "flow": round(flow, 6)})
        t += dt
    blast_start_time = 12.55
    while t < blast_start_time - 0.0001:
        points.append({"time": round(t, 3), "flow": 0.0})
        t += dt
    
    # ATS26-26: PEF = 11.595 L/s, Decay = 2.7200, RiseTime = 50.8 ms
    pef = 11.595
    decay = 2.7200
    tau = 1.0 / decay
    rise_time = 0.0635  # Approx 50.8ms * 1.25
    hold_time = 0.20
    blast_end_time = 18.0
    
    while t <= blast_end_time + 0.0001:
        t_blast = t - blast_start_time
        flow = 0.0
        if t_blast <= rise_time:
             flow = pef * (t_blast / rise_time)
        elif t_blast <= (rise_time + hold_time):
             flow = pef
        else:
             decay_time = t_blast - (rise_time + hold_time)
             flow = pef * math.exp(-decay_time / tau)
        points.append({"time": round(t, 3), "flow": round(flow, 6)})
        t += dt
    return points

def update_json():
    if not os.path.exists(JSON_PATH):
        print(f"Error: {JSON_PATH} not found.")
        return

    try:
        with open(JSON_PATH, 'r') as f:
            data = json.load(f)
    except json.JSONDecodeError:
        print("Error: Invalid JSON format.")
        data = {}

    # Update curves
    data['curve_7'] = {"data_points": generate_curve_7_data()}
    data['curve_8'] = {"data_points": generate_curve_8_data()}
    data['curve_9'] = {"data_points": generate_curve_9_data()}
    data['curve_10'] = {"data_points": generate_curve_10_data()}
    data['curve_11'] = {"data_points": generate_curve_11_data()}
    data['curve_12'] = {"data_points": generate_curve_12_data()}
    data['curve_13'] = {"data_points": generate_curve_13_data()}
    data['curve_14'] = {"data_points": generate_curve_14_data()}
    data['curve_15'] = {"data_points": generate_curve_15_data()}
    data['curve_16'] = {"data_points": generate_curve_16_data()}
    data['curve_17'] = {"data_points": generate_curve_17_data()}
    data['curve_18'] = {"data_points": generate_curve_18_data()}
    data['curve_19'] = {"data_points": generate_curve_19_data()}
    data['curve_20'] = {"data_points": generate_curve_20_data()}
    data['curve_21'] = {"data_points": generate_curve_21_data()}
    data['curve_22'] = {"data_points": generate_curve_22_data()}
    data['curve_23'] = {"data_points": generate_curve_23_data()}
    data['curve_24'] = {"data_points": generate_curve_24_data()}
    data['curve_25'] = {"data_points": generate_curve_25_data()}
    data['curve_26'] = {"data_points": generate_curve_26_data()}
    
    # Write back
    with open(JSON_PATH, 'w') as f:
        json.dump(data, f, indent=4)
        
    print(f"Successfully updated curves 7-26 in {JSON_PATH}")

if __name__ == "__main__":
    update_json()
