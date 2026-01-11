import json
import math

def generate_curve_2():
    data_points = []
    dt = 0.01
    
    # ==========================
    # ATS26 Curve 2 Parameters
    # ==========================
    pef = 10.808
    # decay k=2.9230 => tau = 0.3421
    tau = 0.3421
    rise_time_target = 0.056
    
    # Phases
    # 1. Tidal Breathing: 0 - 11s
    # 2. Deep Inhale: 11.08 Start
    #    Target Volume: 5.5 L (To cover FEV1 3.85L comfortably)
    #    Let's use a flow of -3.0 L/s. Duration = 1.83s.
    #    11.08s -> 12.91s
    # 3. Wait: 12.91s -> 13.20s (Buffer)
    # 4. Blast: 13.20s
    
    # 1. Tidal Breathing (0 - 11s)
    t = 0.0
    while t <= 11.0:
        flow = -0.5 * math.sin(math.pi * t)
        data_points.append({"time": round(t, 2), "flow": round(flow, 4)})
        t += dt
        
    # 2. Deep Inhalation (11.08s Start)
    start_deep_time = 11.08
    # Inhale duration to get 5.5L at -3.0 L/s is 1.83s
    end_deep_time = 11.08 + 1.83 # ~12.91s
    
    start_flow = -2.59
    end_flow = 0.0
    
    # Transition 11.0 -> 11.08 (Linear from 0 to -3.0)
    while t < start_deep_time:
        progress = (t - 11.0) / 0.08
        current_flow = start_flow * progress
        data_points.append({"time": round(t, 2), "flow": round(current_flow, 4)})
        t += dt

    # Steady Inhale or Ramp? Let's use Ramp for smoother stop like Curve 1
    # Ramp from -3.0 to 0 ? Volume = 0.5 * 1.83 * 3 = 2.75L (TOO LOW)
    # We need to HOLD -3.0 for some time or use a trapezoid.
    # Let's use CONSTANT -3.0 then Ramp down quickly.
    
    ramp_down_duration = 0.2
    steady_duration = 1.83 - ramp_down_duration # 1.63s
    steady_end_time = start_deep_time + steady_duration # 12.71
    end_deep_total_time = steady_end_time + ramp_down_duration # 12.91
    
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
        
    # 3. Wait (0.3s buffer)
    blast_start_time = end_deep_total_time + 0.3 # 13.21s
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
        "curve_2": {
            "data_points": data_points
        }
    }
    
    with open("ats26_hardcoded_curves.json", "w") as f:
        json.dump(output, f, indent=4)

if __name__ == "__main__":
    generate_curve_2()
