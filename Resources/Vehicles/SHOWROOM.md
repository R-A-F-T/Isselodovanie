# Автосалон и дорожный трафик

Семь наборов игровых мешей получены из шести моделей Sketchfab. У всех исходников лицензия [Creative Commons Attribution 4.0 International](https://creativecommons.org/licenses/by/4.0/). Авторство и ссылки также сохранены в метаданных GLB и каталоге `Content/Rules/showroom_assets.json`.

| Файл | Исходная работа | Автор |
| --- | --- | --- |
| `ready_uaz.glb` | [Uaz 452](https://sketchfab.com/3d-models/uaz-452-4f45aa2e9180437b9687b3d567069ca9) | [Sergey Egelsky](https://sketchfab.com/egelsky) |
| `ready_niva.glb` | [Lada Niva Low Poly](https://sketchfab.com/3d-models/lada-niva-low-poly-f685db8377ef4979839d7a99d63aeb8f) | [kuwalol93](https://sketchfab.com/kuwalol93) |
| `ready_priora.glb` | [LADA Priora VAZ-2170](https://sketchfab.com/3d-models/lada-priora-vaz-2170-4c67aa9408564f989460878c374dcb0f) | [Okopchi](https://sketchfab.com/Okopchi), в архиве EREMA_GEP |
| `ready_bmw.glb` | [BMW E34 “Unturned II styled”](https://sketchfab.com/3d-models/bmw-e34-unturned-ii-styled-22e242704012484ca4c7210535218255) | [JPepe](https://sketchfab.com/jpepe) |
| `ready_mark2.glb` | [Toyota Mark II Jzx100](https://sketchfab.com/3d-models/toyota-mark-ii-jzx100-383483429d0e43378b7e049804b08fc4) | [own.guest](https://sketchfab.com/own.guest) |
| `ready_vaz2109.glb`, `ready_vaz2114.glb` | [Lada Samara](https://sketchfab.com/3d-models/lada-samara-618faa96c84b41ccab437ae32e78e327) | [Broniev](https://sketchfab.com/Broniev), в архиве Broniev.Maxim |

## Изменения

Изменены масштаб и ориентация, разделены подвижные панели и окна, заданы оси колёс и шарниры. Настроены материалы, восстановлены нормали, добавлены элементы салона и моторного отсека. В версии для трафика кузов собран в один меш с двумя отдельными осями.

ВАЗ-2114 — игровая переработка пятидверной «Самары» Broniev. У неё собственное оформление передней части, порогов и бамперов, спойлер на двери багажника и другой цвет кузова. При распространении сборок сохраните этот список авторов, ссылки, лицензию и описание изменений.

## Повторная подготовка

Для запуска игры достаточно файлов из репозитория. `Play.command` вызывает импорт через Unreal Interchange. Загрузки из сети при запуске нет.

Для пересборки моделей на машине разработчика нужен Python 3.10+ с NumPy. Исходные GLB из открытого архива [Objaverse](https://huggingface.co/datasets/allenai/objaverse) перечислены ниже. Сохраните файлы под исходными именами в отдельном каталоге. SHA-256 для каждого файла закреплён в `Tools/prepare_showroom.py` и проверяется до чтения геометрии.

- [УАЗ-452](https://huggingface.co/datasets/allenai/objaverse/resolve/main/glbs/000-127/4f45aa2e9180437b9687b3d567069ca9.glb)
- [Нива](https://huggingface.co/datasets/allenai/objaverse/resolve/main/glbs/000-091/f685db8377ef4979839d7a99d63aeb8f.glb)
- [Приора](https://huggingface.co/datasets/allenai/objaverse/resolve/main/glbs/000-103/4c67aa9408564f989460878c374dcb0f.glb)
- [BMW E34](https://huggingface.co/datasets/allenai/objaverse/resolve/main/glbs/000-062/22e242704012484ca4c7210535218255.glb)
- [Toyota Mark II](https://huggingface.co/datasets/allenai/objaverse/resolve/main/glbs/000-110/383483429d0e43378b7e049804b08fc4.glb)
- [Самара](https://huggingface.co/datasets/allenai/objaverse/resolve/main/glbs/000-129/618faa96c84b41ccab437ae32e78e327.glb)

Из корня проекта выполните `python3 Tools/prepare_showroom.py /путь/к/оригиналам`. Включайте GLB и обновлённый каталог в одну ревизию. Для проверки готовых файлов достаточно `python3 Tools/verify_showroom.py` без сторонних пакетов.
