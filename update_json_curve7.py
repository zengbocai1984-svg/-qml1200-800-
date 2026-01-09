
import json
import math
import os

JSON_PATH = '/home/zengbocai/Desktop/Pulmonary/ats26_hardcoded_curves.json'

def generate_curve_7_data():
    points = []
    t = 0.0
    dt = 0.01
    
    # Constants
    PI = 3.1415926535
    
    # 1. Tidal Breathing (0 - 11s)
    while t <= 11.0001:
        flow = 0.5 * math.sin(PI * t)
        points.append({"time": round(t, 3), "flow": round(flow, 6)})
        t += dt

    # 2. Deep Inhale (11.0s - 12.30s)
    deep_start = 11.0
    deep_end = 12.30
    peak_inhale_flow = -1.8 
    
    while t <= deep_end + 0.0001:
        progress = (t - deep_start) / (deep_end - deep_start)
        flow = peak_inhale_flow * math.sin(PI * progress)
        points.append({"time": round(t, 3), "flow": round(flow, 6)})
        t += dt

    # 3. Wait (12.30 -> 12.55)
    blast_start_time = 12.55
    while t < blast_start_time - 0.0001:
        points.append({"time": round(t, 3), "flow": 0.0})
        t += dt
        
    # 4. Blast Exhalation (PEF=2.506, decay=2.7877)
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

    # Generate Curve 7 data
    curve7_points = generate_curve_7_data()
    
    # Update or add curve_7
    data['curve_7'] = {
        "data_points": curve7_points
    }
    
    # Write back
    with open(JSON_PATH, 'w') as f:
        json.dump(data, f, indent=4)
        
    print(f"Successfully updated curve_7 in {JSON_PATH}")
    print(f"Curve 7 has {len(curve7_points)} points.")

if __name__ == "__main__":
    update_json()
