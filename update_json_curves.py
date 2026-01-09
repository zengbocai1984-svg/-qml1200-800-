
import json
import math
import os

JSON_PATH = '/home/zengbocai/Desktop/Pulmonary/ats26_hardcoded_curves.json'

def generate_curve_7_data():
    points = []
    t = 0.0
    dt = 0.01
    PI = 3.1415926535
    
    # Tidal
    while t <= 11.0001:
        flow = 0.5 * math.sin(PI * t)
        points.append({"time": round(t, 3), "flow": round(flow, 6)})
        t += dt

    # Deep Inhale
    deep_start = 11.0
    deep_end = 12.30
    peak_inhale_flow = -1.8 
    while t <= deep_end + 0.0001:
        progress = (t - deep_start) / (deep_end - deep_start)
        flow = peak_inhale_flow * math.sin(PI * progress)
        points.append({"time": round(t, 3), "flow": round(flow, 6)})
        t += dt

    # Wait
    blast_start_time = 12.55
    while t < blast_start_time - 0.0001:
        points.append({"time": round(t, 3), "flow": 0.0})
        t += dt
        
    # Blast Exhalation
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
    
    # 1. Tidal
    while t <= 11.0001:
        flow = 0.5 * math.sin(PI * t)
        points.append({"time": round(t, 3), "flow": round(flow, 6)})
        t += dt

    # 2. Deep Inhale
    deep_start = 11.0
    deep_end = 12.30
    peak_inhale_flow = -1.6  
    while t <= deep_end + 0.0001:
        progress = (t - deep_start) / (deep_end - deep_start)
        flow = peak_inhale_flow * math.sin(PI * progress)
        points.append({"time": round(t, 3), "flow": round(flow, 6)})
        t += dt

    # 3. Wait
    blast_start_time = 12.55
    while t < blast_start_time - 0.0001:
        points.append({"time": round(t, 3), "flow": 0.0})
        t += dt
        
    # 4. Blast Exhalation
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
    
    # 1. Tidal
    while t <= 11.0001:
        flow = 0.5 * math.sin(PI * t)
        points.append({"time": round(t, 3), "flow": round(flow, 6)})
        t += dt

    # 2. Deep Inhale
    deep_start = 11.0
    deep_end = 12.30
    peak_inhale_flow = -2.2 
    while t <= deep_end + 0.0001:
        progress = (t - deep_start) / (deep_end - deep_start)
        flow = peak_inhale_flow * math.sin(PI * progress)
        points.append({"time": round(t, 3), "flow": round(flow, 6)})
        t += dt

    # 3. Wait
    blast_start_time = 12.55
    while t < blast_start_time - 0.0001:
        points.append({"time": round(t, 3), "flow": 0.0})
        t += dt
        
    # 4. Blast Exhalation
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
    
    # 1. Tidal
    while t <= 11.0001:
        flow = 0.5 * math.sin(PI * t)
        points.append({"time": round(t, 3), "flow": round(flow, 6)})
        t += dt

    # 2. Deep Inhale
    deep_start = 11.0
    deep_end = 12.30
    peak_inhale_flow = -2.0
    while t <= deep_end + 0.0001:
        progress = (t - deep_start) / (deep_end - deep_start)
        flow = peak_inhale_flow * math.sin(PI * progress)
        points.append({"time": round(t, 3), "flow": round(flow, 6)})
        t += dt

    # 3. Wait
    blast_start_time = 12.55
    while t < blast_start_time - 0.0001:
        points.append({"time": round(t, 3), "flow": 0.0})
        t += dt
        
    # 4. Blast Exhalation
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
    
    # 1. Tidal
    while t <= 11.0001:
        flow = 0.5 * math.sin(PI * t)
        points.append({"time": round(t, 3), "flow": round(flow, 6)})
        t += dt

    # 2. Deep Inhale
    deep_start = 11.0
    deep_end = 12.30
    peak_inhale_flow = -2.3
    while t <= deep_end + 0.0001:
        progress = (t - deep_start) / (deep_end - deep_start)
        flow = peak_inhale_flow * math.sin(PI * progress)
        points.append({"time": round(t, 3), "flow": round(flow, 6)})
        t += dt

    # 3. Wait
    blast_start_time = 12.55
    while t < blast_start_time - 0.0001:
        points.append({"time": round(t, 3), "flow": 0.0})
        t += dt
        
    # 4. Blast Exhalation
    # ATS26-11: PEF = 6.857 L/s, Decay = 3.8608, RiseTime = 81.6 ms
    pef = 6.857
    decay = 3.8608
    tau = 1.0 / decay
    rise_time = 0.102  # Approx 81.6ms * 1.25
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
    
    # Write back
    with open(JSON_PATH, 'w') as f:
        json.dump(data, f, indent=4)
        
    print(f"Successfully updated curves 7-11 in {JSON_PATH}")

if __name__ == "__main__":
    update_json()
