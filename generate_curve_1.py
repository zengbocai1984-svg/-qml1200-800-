import json
import math

def generate_curve_1():
    data_points = []
    dt = 0.01
    
    # ==========================
    # ATS26 Curve 1 Parameters
    # ==========================
    pef = 7.441
    # decay coeff k = 2.1859 => tau = 1 / 2.1859 = 0.45747
    # Adjusted tau to hit 0.635 L/s at 14.0s
    tau = 0.48
    
    # Phases
    # 1. Tidal Breathing: 0 - 11s
    # 2. Deep Inhale: 11.1 - 12.28s (Need to inhale > FVC. Curve 1 FVC approx 4-5L. Let's aim for 5.0L)
    # 3. Wait: 12.28 - 12.58s
    # 4. Blast: 12.58 - 16.30s (Hold 0.2s)
    
    # 1. Tidal Breathing
    t = 0.0
    while t <= 11.0:
        flow = -0.5 * math.sin(math.pi * t)
        data_points.append({"time": round(t, 2), "flow": round(flow, 4)})
        t += dt
        
    # 2. Deep Inhalation (11.1s - 12.28s)
    start_deep_time = 11.1
    end_deep_time = 12.28
    
    # Target Inhale Volume: 5.0 L
    # Duration: 1.18 s
    # Peak Inhale Flow needed approx -8.5 L/s if triangular, or -4.24 L/s if constant.
    # User liked the "Ramp down to 0" shape (-X to 0).
    # Area of triangle = 0.5 * base * height = 5.0
    # 0.5 * 1.18 * height = 5.0 => height = 8.47 L/s.
    # This might be too fast (-8.47 L/s). 
    # Let's try a constant flow inhalation for Curve 1 to be safe, or a trapezoid.
    # Or maybe user prefers the same shape: Start at X, end at 0.
    # Let's try Start at -6.0 L/s, End at 0. Volume = 0.5*1.18*6 = 3.54L.
    # Wait, 3.54L might be barely enough for FEV1=3.38L.
    # Let's start at -7.0 L/s. Volume = 4.13L.
    
    # Target Inhale Volume:
    # Max Flow requested: -2.644 L/s at 11.08s
    
    start_flow = -2.644
    end_flow = 0.0
    
    # Transition 11.0 -> 11.08 (Linear from 0 to -2.644)
    # Start deep inhale officially at 11.08
    start_deep_time = 11.08
    
    while t < start_deep_time:
        progress = (t - 11.0) / 0.08
        current_flow = start_flow * progress
        data_points.append({"time": round(t, 2), "flow": round(current_flow, 4)})
        t += dt

    # Ramp down from 11.08 to 12.28
    while t <= end_deep_time:
        progress = (t - start_deep_time) / (end_deep_time - start_deep_time)
        current_flow = start_flow + (end_flow - start_flow) * progress
        data_points.append({"time": round(t, 2), "flow": round(current_flow, 4)})
        t += dt
        
    # 3. Wait
    # Target Peak Time: 12.62s
    # Rise Time: 0.094s
    # Start Time = 12.62 - 0.094 = 12.526s -> 12.53s
    blast_start_time = 12.53
    while t < blast_start_time:
        data_points.append({"time": round(t, 2), "flow": 0.0})
        t += dt
        
    # 4. Blast with Hold (Curve 1)
    blast_end_time = 16.30
    rise_time = 0.094 # 93.9ms from standard
    # Round rise_time to fit dt grid better? 0.09 or 0.10. Let's use exact calc.
    hold_time = 0.20
    
    while t <= blast_end_time:
        t_blast = t - blast_start_time
        flow = 0.0
        
        if t_blast <= rise_time:
             # Rise linear
             flow = pef * (t_blast / rise_time)
        elif t_blast <= (rise_time + hold_time):
             # Hold
             flow = pef
        else:
             # Decay
             decay_time = t_blast - (rise_time + hold_time)
             flow = pef * math.exp(-decay_time / tau)
             
        data_points.append({"time": round(t, 2), "flow": round(flow, 4)})
        t += dt

    # 0 at end
    data_points.append({"time": round(t, 2), "flow": 0.0})

    output = {
        "curve_1": {
            "data_points": data_points
        }
    }
    
    with open("ats26_hardcoded_curves.json", "w") as f:
        json.dump(output, f, indent=4)

if __name__ == "__main__":
    generate_curve_1()
