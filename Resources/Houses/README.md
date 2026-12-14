# Дома Урала

В игре используются две модели по лицензии [Creative Commons Attribution 4.0](https://creativecommons.org/licenses/by/4.0/). Авторство и адреса оригиналов также сохранены в каждом GLB.

* **Quarter.glb** — [Building Soviet Post-Soviet | Здание Хрущевка](https://sketchfab.com/3d-models/building-soviet-post-soviet-73344cf4255644bb90d939ef7f62021f) от [SeffUwU](https://sketchfab.com/SeffUwU). [Исходный GLB](https://huggingface.co/datasets/allenai/objaverse/resolve/main/glbs/000-052/73344cf4255644bb90d939ef7f62021f.glb).
* **Izba.glb** — [Traditional Russian Cabin (Izba)](https://sketchfab.com/3d-models/traditional-russian-cabin-izba-63f35b42bf3f4b2cb8b15262d5d3b991) от [Mad_Lobster_Workshop](https://sketchfab.com/Mad_Lobster_Workshop). [Исходный GLB](https://huggingface.co/datasets/allenai/objaverse/resolve/main/glbs/000-127/63f35b42bf3f4b2cb8b15262d5d3b991.glb).

В адаптации для игры изменены масштаб и ориентация, объединены геометрия и материалы, преобразованы UV и нормали. Оставлены сжатые цветовые текстуры. Входные группы и сезонные детали добавляются движком.

Готовые GLB входят в репозиторий. Чтобы повторить конвертацию, скачайте оба исходника с именами из ссылок и запустите `python Tools/prepare_houses.py путь/к/исходникам` с установленными numpy и Pillow. Скрипт проверяет контрольные суммы до обработки.
