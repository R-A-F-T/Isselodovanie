# Isselodovanie

«Где-то на Урале» — нативная игра на Unreal Engine 5.8, проект `ALongLife.uproject`.

Свободная игра без обязательного сюжета. ВАЗ-2107 у старта, магазин «Фасоль», гараж, баня и настольный теннис.

## Запуск

Установите Unreal Engine 5.8 и инструменты C++ для своей системы. На macOS нужен Xcode с Metal Toolchain.

```sh
python3 Tools/unreal.py play
```

`Play.command`, `Play.bat` и `Play.sh` — альтернативные точки запуска. Подробности исходного проекта: `README.txt`.

## Управление

- WASD — ходьба; Shift — бег; Space — прыжок; Ctrl/C — присесть.
- E — действия рядом с объектом, посадка и выход из машины.
- В машине: W/S — газ и тормоз/задний ход, A/D — руль, H — гудок.
- По умолчанию камера в салоне; Q переключает вид из салона / сзади.
- I — инвентарь, M — карта, J — журнал, K — умения, Esc — пауза.
- Машины ремонтируются в гараже: нужны лом и болты.

## Модель ВАЗ-2107

Модель [Lada 2107](https://sketchfab.com/3d-models/lada-2107-55bd23c141284e758e4eacc01df14037), автор [Aslan](https://sketchfab.com/Aslan_), лицензия [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/).
Сохранены исходные материалы и салон. Руль отделён для анимации вокруг исходной оси. Добавлены управление и камеры.
Исходник: `Resources/Vehicles/lada_2107.glb`; подготовка частей: `python3 Tools/prepare_lada.py`; импорт: `Content/Python/alder_vehicle.py`.

## Проверки

```sh
python3 Tools/unreal.py test
```

Игровые правила проверяются в `Tests/Rules.spec.js` через `Tests/rules_runner.c` и ту же библиотеку QuickJS, которую использует игра.
Кэши, сборки и личные сохранения не включаются в Git.
