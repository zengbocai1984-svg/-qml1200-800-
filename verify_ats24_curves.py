import math

def calculate_flow(curve_num, t):
    # Common Tidal Breathing (0 - 11.0s) for ATS24
    if t <= 11.0:
        return 0.5 * math.sin(math.pi * t)
        
    # Curve specific logic
    if curve_num == 1:
        peak_inhale = -2.5
        pef = 6.49
    elif curve_num == 2:
        peak_inhale = -3.0
        pef = 9.87
    elif curve_num == 3: 
        peak_inhale = -2.0
        pef = 1.38
    else:
        return 0.0

    # 2. Deep Inhalation Rise (11.0s - 11.1s)
    if t <= 11.1:
        progress = (t - 11.0) / 0.1
        if progress < 0: progress = 0
        if progress > 1: progress = 1
        return peak_inhale * math.sin(math.pi * 0.5 * progress)
    
    # 3. Deep Inhalation Recovery (11.1s - 12.28s)
    if t <= 12.28:
        progress = (t - 11.1) / (12.28 - 11.1)
        if progress < 0: progress = 0
        if progress > 1: progress = 1
        return peak_inhale * math.cos(math.pi * 0.5 * progress)
    
    # 4. Blast Rise (12.28s - 12.38s)
    if t < 12.38:
        progress = (t - 12.28) / (12.38 - 12.28)
        return pef * math.sin(math.pi * 0.5 * progress)
        
    # 5. Blast Phase (Simulation Placeholder)
    # The real code uses a table lookup here.
    return 0.0

dt = 0.05
total_time = 13.0
curves_to_check = [1, 2, 3]

print("# ATS24 Curves Data Verification")
print(f"Time Step: {dt}s\n")

for c in curves_to_check:
    print(f"## Curve {c}")
    print("| Time (s) | Flow (L/s) |")
    print("| :--- | :--- |")
    t = 0.0
    while t <= total_time:
        flow = calculate_flow(c, t)
        # Check for key timestamps to ensure we capture peaks
        # (This loop just prints regular intervals)
        print(f"| {t:.2f} | {flow:.4f} |")
        t += dt
    print("\n")
