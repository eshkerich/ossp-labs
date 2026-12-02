import pandas as pd
import matplotlib.pyplot as plt
import os

script_dir = os.path.dirname(os.path.abspath(__file__))
csv_path = os.path.join(script_dir, '..', 'data', 'results.csv')
diagram_dir = os.path.join(script_dir, '..', 'diagrams')

if not os.path.exists(diagram_dir):
    os.makedirs(diagram_dir)

if not os.path.exists(csv_path):
    print(f"Файл {csv_path} не найден. Сначала запустите эксперименты.")
    exit()

df = pd.read_csv(csv_path, names=['size', 'time'])

avg_df = df.groupby('size').mean().reset_index()

plt.figure(figsize=(10, 6))
plt.plot(avg_df['size'], avg_df['time'], marker='o', linestyle='-', color='b', label='Среднее время')
plt.title('Зависимость времени сортировки от размера массива (TCP)')
plt.xlabel('Размер массива (элементов)')
plt.ylabel('Время выполнения (мс)')
plt.grid(True)
plt.legend()

output_img = os.path.join(diagram_dir, 'time_vs_size.png')
plt.savefig(output_img)
print(f"График сохранен в {output_img}")
