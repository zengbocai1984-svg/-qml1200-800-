import math

def calculate_flow(t):
    # 1. Tidal Breathing (0 - 11.0s)
    if t <= 11.0:
        return 0.5 * math.sin(math.pi * t)
    
    # 2. Deep Inhalation Rise (11.0s - 11.1s)
    if t <= 11.1:
        progress = (t - 11.0) / 0.1
        if progress < 0: progress = 0
        if progress > 1: progress = 1
        return -2.5 * math.sin(math.pi * 0.5 * progress)
    
    # 3. Deep Inhalation Recovery (11.1s - 12.28s)
    if t <= 12.28:
        progress = (t - 11.1) / (12.28 - 11.1)
        if progress < 0: progress = 0
        if progress > 1: progress = 1
        return -2.5 * math.cos(math.pi * 0.5 * progress)
    
    # 4. Blast Rise (12.28s - 12.38s)
    if t < 12.38:
        progress = (t - 12.28) / (12.38 - 12.28)
        return 6.49 * math.sin(math.pi * 0.5 * progress)
        
    # 5. Blast Phase
    # This would use table lookup in C++ logic starting at t=12.38
    # For simulation, we just return 0 or placeholder
    return 0.0

dt = 0.01
total_time = 13.0
t = 0.0

print("Time,Flow")
while t <= total_time:
    flow = calculate_flow(t)
    print(f"{t:.2f},{flow:.4f}")
    t += dt
