import json
import math

def generate_curve_3():
    data_points = []
    dt = 0.01
    
    # ==========================
    # ATS26 Curve 3 Parameters
    # ==========================
    pef = 4.794
    # decay k=4.3056 => tau = 0.23225
    tau = 0.23225
    rise_time_target = 0.069
    
    # Phases
    # 1. Tidal Breathing: 0 - 11s
    # 2. Deep Inhale: 11.08s Start. Flow -3.0 L/s. End at 12.30s.
    #    Volume = ~3.6L (Enough for FEV1 1.3L)
    # 3. Wait: 12.30s -> 12.55s
    # 4. Blast: 12.55s Start. Peak at 12.62s.
    
    # 1. Tidal Breathing (0 - 11s)
    t = 0.0
    while t <= 11.0:
        flow = -0.5 * math.sin(math.pi * t)
        data_points.append({"time": round(t, 2), "flow": round(flow, 4)})
        t += dt
        
    # 2. Deep Inhalation (11.08s Start)
    start_deep_time = 11.08
    
    # End Inhale Ramp Down at 12.30
    end_deep_total_time = 12.30
    ramp_down_duration = 0.2
    steady_end_time = end_deep_total_time - ramp_down_duration # 12.10
    
    start_flow = -0.854
    
    # Transition 11.0 -> 11.08
    while t < start_deep_time:
        progress = (t - 11.0) / 0.08
        current_flow = start_flow * progress
        data_points.append({"time": round(t, 2), "flow": round(current_flow, 4)})
        t += dt

    # Steady at -3.0
    while t < steady_end_time:
        data_points.append({"time": round(t, 2), "flow": start_flow})
        t += dt
        
    # Ramp down to 0
    while t <= end_deep_total_time:
        progress = (t - steady_end_time) / ramp_down_duration
        current_flow = start_flow * (1.0 - progress)
        data_points.append({"time": round(t, 2), "flow": round(current_flow, 4)})
        t += dt
        
    # 3. Wait (12.30 -> 12.55)
    # Target Peak Time = 12.62s
    # Rise = 0.069s
    # Start = 12.62 - 0.069 = 12.551s -> 12.55s
    blast_start_time = 12.55
    while t < blast_start_time:
        data_points.append({"time": round(t, 2), "flow": 0.0})
        t += dt
        
    # 4. Blast with Hold
    blast_end_time = 17.0
    rise_time = rise_time_target
    hold_time = 0.20 # Keep 0.2s hold
    
    while t <= blast_end_time:
        t_blast = t - blast_start_time
        flow = 0.0
        
        if t_blast <= rise_time:
             flow = pef * (t_blast / rise_time)
        elif t_blast <= (rise_time + hold_time):
             flow = pef
        else:
             decay_time = t_blast - (rise_time + hold_time)
             flow = pef * math.exp(-decay_time / tau)
             
        data_points.append({"time": round(t, 2), "flow": round(flow, 4)})
        t += dt

    data_points.append({"time": round(t, 2), "flow": 0.0})

    output = {
        "curve_3": {
            "data_points": data_points
        }
    }
    
    with open("ats26_hardcoded_curves.json", "w") as f:
        json.dump(output, f, indent=4)

if __name__ == "__main__":
    generate_curve_3()
