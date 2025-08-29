# Arduino_pro_micro_gameHid

使用 Arduino_pro_micro 制作 HID 键鼠,可通过 Python 或其它编程语言控制调用

修改硬件信息需要替换 arduino ide 文件
ide 2.x 默认路径 C:\Users\ovo\AppData\Local\Arduino15\packages\arduino\hardware\avr
将 1.8.6 文件夹拖入替换

通过 dll 调用时需要把 arduino.dll 与 hidapi.dll 放在同一目录
