#!/bin/bash

# Компилируем программу
gcc -o valentine main.c -lrt -pthread

# Инициализируем разделяемую память и семафоры
./valentine -1

# Запускаем студентку в фоновом режиме
./valentine -2 &

# Запускаем поклонников
for i in {0..4}; do
    ./valentine $i &
done

echo "Для завершения программы нажмите Ctrl+C"
wait 