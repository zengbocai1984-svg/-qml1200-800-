
import json

try:
    with open('/home/zengbocai/Desktop/Pulmonary/ats26_hardcoded_curves.json', 'r') as f:
        data = json.load(f)
        
    if 'curve_2' in data:
        points = data['curve_2']['data_points']
        min_flow = min(p['flow'] for p in points)
        print(f"Curve 2 Min Flow: {min_flow}")
    else:
        print("Curve 2 not found in JSON")

except Exception as e:
    print(f"Error: {e}")
