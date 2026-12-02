import pandas as pd
import matplotlib.pyplot as plt
import os

script_dir = os.path.dirname(os.path.abspath(__file__))
csv_path = os.path.join(script_dir, '..', 'data', 'results.csv')
diagram_dir = os.path.join(script_dir, '..', 'diagrams')

if not os.path.exists(diagram_dir):
    os.makedirs(diagram_dir)

if not os.path.exists(csv_path):
    print(f"File {csv_path} not found.")
    exit()

df = pd.read_csv(csv_path, names=['size', 'total_time', 'server_time'])
avg_df = df.groupby('size').mean().reset_index()

plt.figure(figsize=(12, 6))
plt.plot(avg_df['size'], avg_df['total_time'], marker='o', linestyle='-', color='r', label='Total Time (RTT + Sort)')
plt.plot(avg_df['size'], avg_df['server_time'], marker='s', linestyle='-', color='b', label='Server Sort Time')

plt.title('Network Delay vs Server Computation Time')
plt.xlabel('Array Size (elements)')
plt.ylabel('Time (ms)')
plt.yscale('log')
plt.grid(True, which="both", ls="--")
plt.legend()

output_img = os.path.join(diagram_dir, 'time_vs_size.png')
plt.savefig(output_img)
print(f"Plot saved to {output_img}")
