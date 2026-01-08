import math

def generate_curve_data():
    # Parameters
    tidal_peak = 0.5  # L/s
    tidal_period = 2.0 # seconds
    
    pef = 3.629  # L/s
    
    dt = 0.01
    data_points = []
    
    t = 0.0
    
    # 1. Tidal Breathing Phase (0 - 10.0s)
    # 5 full cycles of 2s each
    # Formula: Flow = -0.5 * sin(pi * t) (Starts with inhalation to be safe)
    tidal_duration = 10.0
    while t < tidal_duration:
        # sin(pi * t): period = 2.0
        # negative sign: start with inhale (flow < 0)
        flow = -tidal_peak * math.sin(math.pi * t)
        data_points.append({
            "time": round(t, 2),
            "flow": round(flow, 4)
        })
        t += dt
        
    # 2. Deep Inhalation Preparation (10.0s - 12.0s)
    # We need to pull the piston to the bottom (negative limit) 
    # to prepare for the full 3L blast.
    # Target Inhale Volume: ~2.5L (standard stroke capacity)
    # Duration: 2.0s
    prep_duration = 2.0
    prep_volume = 2.6
    # To be smooth, we can ramp it. But constant is easier.
    # Flow = - Volume / Time = -2.6 / 2 = -1.3 L/s
    prep_flow = - (prep_volume / prep_duration)
    
    prep_end_time = t + prep_duration
    while t < prep_end_time:
        data_points.append({
            "time": round(t, 2),
            "flow": round(prep_flow, 4)
        })
        t += dt
        
    start_exhale_time = t
    
    # 3. ATS26-5 Exhalation Blast (12.0s onwards)
    exhale_duration = 10.0
    t_exhale = 0.0
    
    while t_exhale <= exhale_duration:
        current_abs_time = start_exhale_time + t_exhale
        flow = 0.0
        
        # ATS26-5 shape approximation
        if t_exhale < 0.12:
            # Rise to 3.629 L/s
            flow = pef * (t_exhale / 0.12)
        else:
            # Decay
            # tau adjusted for FVC ~ 2.46L
            tau = 0.62 
            flow = pef * math.exp(-(t_exhale - 0.12) / tau)
            if flow < 0.01: flow = 0.0
            
        data_points.append({
            "time": round(current_abs_time, 2),
            "flow": round(flow, 4)
        })
        t_exhale += dt
        t += dt

        
    # Construct the final JSON object
    output = {
        "curve_5": {
            "data_points": data_points
        }
    }
    
    return output

if __name__ == "__main__":
    json_data = generate_curve_data()
    
    file_path = "/home/zengbocai/Desktop/Pulmonary/ats26_hardcoded_curves.json"
    
    with open(file_path, 'w') as f:
        json.dump(json_data, f, indent=4)
        
    print(f"Successfully generated curve data to {file_path}")
    print(f"Total points: {len(json_data['curve_5']['data_points'])}")
