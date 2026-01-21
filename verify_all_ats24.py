import math

# Curve Parameters Dictionary
# Key: Curve ID
# Value: { 'pef': float, 'inhale_peak': float }
curve_params = {
    1: {'pef': 6.49, 'inhale_peak': -2.5},
    2: {'pef': 9.87, 'inhale_peak': -3.0},
    3: {'pef': 1.38, 'inhale_peak': -2.0},
    4: {'pef': 2.96, 'inhale_peak': -2.0},
    5: {'pef': 7.54, 'inhale_peak': -1.5},
    6: {'pef': 5.07, 'inhale_peak': -1.5},
    7: {'pef': 4.75, 'inhale_peak': -1.5},
    8: {'pef': 3.45, 'inhale_peak': -1.5},
    9: {'pef': 7.78, 'inhale_peak': -1.5},
    10: {'pef': 4.64, 'inhale_peak': -1.5},
    11: {'pef': 3.71, 'inhale_peak': -1.5},
    12: {'pef': 3.81, 'inhale_peak': -1.5},
    13: {'pef': 5.20, 'inhale_peak': -1.5},
    14: {'pef': 4.36, 'inhale_peak': -1.5},
    15: {'pef': 12.12, 'inhale_peak': -1.5},
    16: {'pef': 7.39, 'inhale_peak': -1.5},
    17: {'pef': 5.26, 'inhale_peak': -1.5},
    18: {'pef': 7.52, 'inhale_peak': -1.5},
    19: {'pef': 5.41, 'inhale_peak': -1.5},
    20: {'pef': 5.82, 'inhale_peak': -1.5},
    21: {'pef': 9.40, 'inhale_peak': -1.5},
    22: {'pef': 5.05, 'inhale_peak': -1.5},
    23: {'pef': 2.87, 'inhale_peak': -1.5},
    24: {'pef': 2.10, 'inhale_peak': -1.5},
}

def calculate_flow(curve_num, t):
    # Common Tidal Breathing (0 - 11.0s) for ATS24
    if t <= 11.0:
        return 0.5 * math.sin(math.pi * t)
    
    params = curve_params.get(curve_num, {'pef': 0, 'inhale_peak': 0})
    peak_inhale = params['inhale_peak']
    pef = params['pef']

    # 2. Deep Inhalation Rise (11.0s - 11.1s)
    if t <= 11.1:
        progress = (t - 11.0) / 0.1
        if progress < 0: progress = 0
        if progress > 1: progress = 1
        return peak_inhale * math.sin(math.pi * 0.5 * progress)
    
    # 3. Deep Inhalation Recovery (11.1s - 12.28s)
    # Note: Curve 6 uses 12.3s end of recovery, others use 12.28s?
    # Generator Code:
    # Curve 6 recovery ends at 12.3
    # Others end at 12.28
    
    recovery_end = 12.28
    if curve_num == 6:
        recovery_end = 12.3
        
    if t <= recovery_end:
        progress = (t - 11.1) / (recovery_end - 11.1)
        if progress < 0: progress = 0
        if progress > 1: progress = 1
        return peak_inhale * math.cos(math.pi * 0.5 * progress)
    
    # 4. Blast Rise (Recovery End - PEF Start)
    # Generator logic varies start time (PEF time)
    # Standard: 12.28 -> 12.38 (except 5, 6, special logic)
    
    pef_time = 12.38
    if curve_num == 5:
        pef_time = 12.45
    elif curve_num == 6:
        pef_time = 12.94 # PEF at 12.94
        
    if t < pef_time:
        progress = (t - recovery_end) / (pef_time - recovery_end)
        if progress < 0: progress = 0
        if progress > 1: progress = 1
        return pef * math.sin(math.pi * 0.5 * progress)
        
    # 5. Blast Phase Decay (Simulated for Verification)
    # This replaces the previous "return 0.0" to show actual motor slowdown.
    
    time_since_pef = t - pef_time
    
    # Specific Decay Profiles for Key Curves (Approximated from C++ Data Tables)
    if curve_num == 1:
        # Curve 1: Rapid decay then linear tail
        # Points relative to PEF time: 0.0->6.49, 0.5->5.50, 1.0->3.20, 1.5->0.34, 2.0->0.03
        if time_since_pef < 0.5:
            return 6.49 + (5.50 - 6.49) * (time_since_pef / 0.5)
        elif time_since_pef < 1.0:
            return 5.50 + (3.20 - 5.50) * ((time_since_pef - 0.5) / 0.5)
        elif time_since_pef < 1.5:
            return 3.20 + (0.34 - 3.20) * ((time_since_pef - 1.0) / 0.5)
        elif time_since_pef < 2.0:
            return 0.34 + (0.03 - 0.34) * ((time_since_pef - 1.5) / 0.5)
        else:
            return max(0, 0.03 * math.exp(-(time_since_pef - 2.0)))

    elif curve_num == 2:
        # Curve 2: Very sharp decay
        # Points: 0.0->9.87, 0.5->7.80, 1.0->3.80, 1.5->0.90, 2.0->0.07
        if time_since_pef < 0.5:
            return 9.87 + (7.80 - 9.87) * (time_since_pef / 0.5)
        elif time_since_pef < 1.0:
            return 7.80 + (3.80 - 7.80) * ((time_since_pef - 0.5) / 0.5)
        elif time_since_pef < 1.5:
            return 3.80 + (0.90 - 3.80) * ((time_since_pef - 1.0) / 0.5)
        elif time_since_pef < 2.0:
            return 0.90 + (0.07 - 0.90) * ((time_since_pef - 1.5) / 0.5)
        else:
            return max(0, 0.07 * math.exp(-(time_since_pef - 2.0) * 2))

    elif curve_num == 3:
        # Curve 3: Slow decay (Obstructive/Prolonged)
        # Points: 0.0->1.38, 0.5->1.20, 1.5->0.80, 2.5->0.50, 4.5->0.20
        # PEF at 12.38. 12.38+0.5=12.88
        if time_since_pef < 0.5:
            return 1.38 + (1.20 - 1.38) * (time_since_pef / 0.5)
        elif time_since_pef < 1.5:
            return 1.20 + (0.80 - 1.20) * ((time_since_pef - 0.5) / 1.0)
        elif time_since_pef < 2.5:
            return 0.80 + (0.50 - 0.80) * ((time_since_pef - 1.5) / 1.0)
        elif time_since_pef < 4.5:
            return 0.50 + (0.20 - 0.50) * ((time_since_pef - 2.5) / 2.0)
        else:
            return max(0, 0.20 * math.exp(-(time_since_pef - 4.5) * 0.5))
            
    else:
        # Generic Decay for other curves (Exponential)
        # Decay to 10% of PEF in 1.5 seconds
        k = 2.0 
        return pef * math.exp(-k * time_since_pef)


dt = 0.05
total_time = 13.5 # Enough to capture PEF rise
curves_to_check = sorted(curve_params.keys())

print("# ATS24 All Curves Verification Data")
print(f"Time Step: {dt}s\n")

for c in curves_to_check:
    print(f"## Curve {c}")
    print(f"Params: PEF={curve_params[c]['pef']}, Inhale Peak={curve_params[c]['inhale_peak']}")
    print("| Time (s) | Flow (L/s) |")
    print("| :--- | :--- |")
    t = 0.0
    while t <= total_time:
        flow = calculate_flow(c, t)
        print(f"| {t:.2f} | {flow:.4f} |")
        t += dt
    print("\n")
