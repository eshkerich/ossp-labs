import pandas as pd
import matplotlib.pyplot as plt
import os

script_dir = os.path.dirname(os.path.abspath(__file__))

data_path = os.path.join(script_dir, '..', 'data', 'result.csv')
diagram_dir = os.path.join(script_dir, '..', 'diagrams')

os.makedirs(diagram_dir, exist_ok=True)

df = pd.read_csv(data_path)

plt.figure(figsize=(10, 6))
plt.bar(df['Load_Mode'] + " " + df['Measurement'].astype(str), df['Memory_MB'], color=['green', 'orange', 'red'])
plt.title('Использование памяти процесса при различной нагрузке')
plt.xlabel('Режим нагрузки и номер измерения')
plt.ylabel('Память (MB)')
plt.xticks(rotation=45)
plt.grid(axis='y', linestyle='--', alpha=0.7)
plt.tight_layout()
plt.savefig(os.path.join(diagram_dir, 'memory_usage_graph.png'))
plt.close()

plt.figure(figsize=(8, 5))
avg_threads = df.groupby('Load_Mode')['Threads'].mean()
avg_threads.plot(kind='line', marker='o', color='blue', linewidth=2)
plt.title('Среднее количество потоков в зависимости от нагрузки')
plt.xlabel('Режим нагрузки')
plt.ylabel('Количество потоков')
plt.grid(True)
plt.tight_layout()
plt.savefig(os.path.join(diagram_dir, 'threads_graph.png'))
plt.close()

print("Графики успешно сохранены в папку LR6/diagrams/")
