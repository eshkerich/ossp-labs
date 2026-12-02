import pandas as pd
import matplotlib.pyplot as plt
import os

base_dir = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
data_path = os.path.join(base_dir, 'data', 'results.csv')
diagrams_dir = os.path.join(base_dir, 'diagrams')

if not os.path.exists(diagrams_dir):
    os.makedirs(diagrams_dir)

try:
    df = pd.read_csv(data_path)
except FileNotFoundError:
    print("Ошибка: Сначала создайте results.csv в папке data/")
    exit(1)

mean_df = df.groupby('Config').mean().reset_index()

plt.figure(figsize=(8, 5))
plt.bar(mean_df['Config'].astype(str), mean_df['Throughput_req_sec'], color=['blue', 'green'])
plt.title('Зависимость пропускной способности от емкости очереди')
plt.xlabel('Емкость очереди (элементов)')
plt.ylabel('Пропускная способность (заявок/сек)')
plt.grid(axis='y')
plt.savefig(os.path.join(diagrams_dir, 'throughput.png'))
plt.close()

plt.figure(figsize=(8, 5))
plt.bar(mean_df['Config'].astype(str), mean_df['TotalBlockTime_ms'], color=['orange', 'red'])
plt.title('Зависимость времени блокировки от емкости очереди')
plt.xlabel('Емкость очереди (элементов)')
plt.ylabel('Суммарное время блокировки (мс)')
plt.grid(axis='y')
plt.savefig(os.path.join(diagrams_dir, 'block_time.png'))
plt.close()

print("Графики успешно построены и сохранены в папку diagrams/")
