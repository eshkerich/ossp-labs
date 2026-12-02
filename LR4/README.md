# Лабораторная работа №4. Вариант 16. Ограниченные очереди

## Описание
Моделирование многоступенчатой системы обработки заявок (`Generator -> Stage 1 -> Stage 2 -> Stage 3 -> Collector`). 
Между ступенями реализованы ограниченные FIFO-очереди. При заполнении очереди рабочий поток ожидает освобождения места.

## Требования к среде
- ОС: Windows
- Компилятор: GCC (MinGW) или MSVC
- Python 3.x (для построения графиков)

## Сборка и запуск
1. Перейдите в папку `src`.
2. Скомпилируйте программу:
   ```bash
   gcc main.c -o main.exe -O2
   ```
3. Запустите программу:
   ```bash
   ./main.exe 4 или ./main.exe 32
   ```
## Архитектура

```mermaid
graph TD
    subgraph System ["Многоступенчатая система массового обслуживания"]
        Gen["Generator<br/>(1 поток)"]
        
        Q1[("Queue 1<br/>FIFO<br/>Cap: 4/32")]
        Q2[("Queue 2<br/>FIFO<br/>Cap: 4/32")]
        Q3[("Queue 3<br/>FIFO<br/>Cap: 4/32")]
        Q4[("Queue 4<br/>FIFO<br/>Cap: 4/32")]
        
        subgraph Stage1 ["Ступень 1"]
            W11["Worker 1.1"]
            W12["Worker 1.2"]
        end
        
        subgraph Stage2 ["Ступень 2"]
            W21["Worker 2.1"]
            W22["Worker 2.2"]
        end
        
        subgraph Stage3 ["Ступень 3"]
            W31["Worker 3.1"]
            W32["Worker 3.2"]
        end
        
        Col["Collector<br/>(1 поток)"]
        
        Gen -->|Push| Q1
        Q1 -->|Pop| W11
        Q1 -->|Pop| W12
        
        W11 -->|Push| Q2
        W12 -->|Push| Q2
        
        Q2 -->|Pop| W21
        Q2 -->|Pop| W22
        
        W21 -->|Push| Q3
        W22 -->|Push| Q3
        
        Q3 -->|Pop| W31
        Q3 -->|Pop| W32
        
        W31 -->|Push| Q4
        W32 -->|Push| Q4
        
        Q4 -->|Pop| Col
    end
    
    classDef queue fill:#e1f5fe,stroke:#03a9f4,stroke-width:2px,color:#000;
    classDef worker fill:#f3e5f5,stroke:#9c27b0,stroke-width:2px,color:#000;
    classDef io fill:#e8f5e9,stroke:#4caf50,stroke-width:2px,color:#000;
    
    class Q1,Q2,Q3,Q4 queue;
    class W11,W12,W21,W22,W31,W32 worker;
    class Gen,Col io;
```
