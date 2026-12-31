# Dirty Profit 0.3.1 — 60 слитков и новый движок

**[Дневник разработки](https://github.com/HsSaab/ZavodGame/blob/v0.3.1/README.md) · [English devlog](https://github.com/HsSaab/ZavodGame/blob/v0.3.1/README.en.md)**

20 декабря 1991 года. На складе 60 единиц руды, в цехе одна печь, на счёте 16 000 ₽. Отправить первую партию железа покупателю или занять часть линии токарным станком и начать выпускать крепёж?

![Восемь секунд работы развитого цеха в Dirty Profit 0.3.1](https://raw.githubusercontent.com/HsSaab/ZavodGame/v0.3.1/preview/0.3.1/workshop.gif)

В **0.3.1** мы перенесли игру на **Godot 4** и добавили сборки для Linux и macOS. Сохранены цены, длительность смены, 26 рецептов и 86 исследований. Исправили смещение изображения при увеличении и усилили проверку файлов сохранений. Интерфейс игры на русском языке.

**Продолжить смену из 0.3** можно в прежнем формате DP03. Закройте обе игры, сделайте резервную копию и перенесите свои файлы `.sav` из старой папки `saves03` в [папку новой версии](https://github.com/HsSaab/ZavodGame/blob/v0.3.1/README.md#сохранения-и-совместимость). Игра откроется на паузе. Нажмите пробел, чтобы продолжить.

## English

On 20 December 1991, your workshop has one furnace, 60 units of ore and ₽16,000. Ship the first batch of iron for cash or make room for a lathe and start turning out fasteners?

**Dirty Profit 0.3.1** moves the factory to **Godot 4** and brings it to Linux and macOS alongside Windows. Prices, shift length, all 26 recipes and all 86 research projects are unchanged. We fixed a camera alignment issue at fractional zoom and improved save validation. The in-game interface is in Russian.

Version 0.3 saves still work. Back up your `.sav` files and [copy them to the new save folder](https://github.com/HsSaab/ZavodGame/blob/v0.3.1/README.en.md#bringing-your-factory-over-from-03). Press Space to resume.

## Скачать и запустить · Download and play

Распакуйте ZIP своей платформы целиком. Устанавливать Godot не нужно. Нужен OpenGL 3.3.

Extract the entire ZIP for your platform. Godot is included. Requires OpenGL 3.3.

| Система · System | Запуск · Launch |
|---|---|
| [Windows x64](https://github.com/HsSaab/ZavodGame/releases/download/v0.3.1/DirtyProfit-0.3.1-Windows-x64.zip) | `DirtyProfit.exe` · Без подписи издателя / Unsigned |
| [Linux x64](https://github.com/HsSaab/ZavodGame/releases/download/v0.3.1/DirtyProfit-0.3.1-Linux-x64.zip) | `./DirtyProfit.x86_64` · glibc 2.38+ |
| [macOS Universal 2](https://github.com/HsSaab/ZavodGame/releases/download/v0.3.1/DirtyProfit-0.3.1-macOS-Universal2.zip) | `Dirty Profit.app` · Intel + Apple Silicon |

На Mac используется подпись ad hoc без Developer ID и нотарификации. Gatekeeper может заблокировать запуск.

The Mac app is ad hoc signed, without a Developer ID or notarization. Gatekeeper may block it.

[SHA-256](https://github.com/HsSaab/ZavodGame/releases/download/v0.3.1/SHA256SUMS.txt) · [Журнал изменений / Change log](https://github.com/HsSaab/ZavodGame/blob/v0.3.1/docs/DEVLOG-0.3.1.md) · [Проверки / Tests](https://github.com/HsSaab/ZavodGame/blob/v0.3.1/docs/TESTS-0.3.1.md)
