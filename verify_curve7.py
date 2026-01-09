import math

def generate_curve_7():
    points = []
    t = 0.0
    dt = 0.01
    
    # Constants
    PI = 3.1415926535
    
    # 1. Tidal Breathing (0 - 11s)
    # Peak +/- 0.5 L/s, Period 2s => w = pi
    while t <= 11.0001:  # Use epsilon for float comparison safety
        flow = 0.5 * math.sin(PI * t)
        points.append((t, flow))
        t += dt

    # 2. Deep Inhale (11.0s - 12.30s)
    deep_start = 11.0
    deep_end = 12.30
    peak_inhale_flow = -1.8 # Sufficient for FVC=1.55L


    
    while t <= deep_end + 0.0001:
        progress = (t - deep_start) / (deep_end - deep_start)
        # Half sine wave: sin(pi * progress) 0 -> 1 -> 0
        flow = peak_inhale_flow * math.sin(PI * progress)
        points.append((t, flow))
        t += dt

    # 3. Wait (12.30 -> 12.55)
    blast_start_time = 12.55
    while t < blast_start_time - 0.0001:
        points.append((t, 0.0))
        t += dt
        
    # 4. Blast Exhalation (PEF=2.506, decay=2.7877)
    pef = 2.506
    # decay = 2.7877, tau = 1/decay
    decay = 2.7877
    tau = 1.0 / decay
    rise_time = 0.1486
    hold_time = 0.20
    blast_end_time = 17.0
    
    while t <= blast_end_time + 0.0001:
        t_blast = t - blast_start_time
        flow = 0.0
        
        if t_blast <= rise_time:
             # Linear rise
             flow = pef * (t_blast / rise_time)
        elif t_blast <= (rise_time + hold_time):
             # Hold
             flow = pef
        else:
             # Decay
             decay_time = t_blast - (rise_time + hold_time)
             flow = pef * math.exp(-decay_time / tau)
             
        points.append((t, flow))
        t += dt

    return points

if __name__ == "__main__":
    data = generate_curve_7()
    print(f"{'Time(s)':<10} {'Flow(L/s)':<15} {'Phase'}")
    print("-" * 40)
    
    for t, flow in data:
        phase = ""
        if t <= 11.0:
            phase = "Tidal"
        elif t <= 12.30:
            phase = "Deep Inhale"
        elif t < 12.55:
            phase = "Wait"
        else:
            phase = "Blast"
        
        if phase == "Blast":
             print(f"{t:.2f}      {flow:.6f}        {phase}")
        elif phase == "Tidal" and int(t*100) % 50 == 0: # Every 0.5s
             print(f"{t:.2f}      {flow:.6f}        {phase}")
        elif phase == "Deep Inhale" and int(t*100) % 5 == 0: # Every 0.05s
             print(f"{t:.2f}      {flow:.6f}        {phase}")
        elif phase == "Wait":
             print(f"{t:.2f}      {flow:.6f}        {phase}")
