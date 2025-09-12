/*
 *  HID 版：完全去掉串口，零 Serial 调用
 */

#include <HID-Project.h>
#include <HID-Settings.h>

/* ---------- 1. HID 全局变量 ---------- */
uint8_t hidReport[64];  // RawHID 64 B 缓冲区
String hidLineBuf;      // 行缓冲

/* ---------- 2. 原键盘/鼠标映射表 ---------- */
struct KeyMap {
  const char* name;
  KeyboardKeycode key;
};
const KeyMap KEY_MAP[] = {
  { "A", KEY_A }, { "B", KEY_B }, { "C", KEY_C }, { "D", KEY_D }, { "E", KEY_E }, { "F", KEY_F }, { "G", KEY_G }, { "H", KEY_H }, { "I", KEY_I }, { "J", KEY_J }, { "K", KEY_K }, { "L", KEY_L }, { "M", KEY_M }, { "N", KEY_N }, { "O", KEY_O }, { "P", KEY_P }, { "Q", KEY_Q }, { "R", KEY_R }, { "S", KEY_S }, { "T", KEY_T }, { "U", KEY_U }, { "V", KEY_V }, { "W", KEY_W }, { "X", KEY_X }, { "Y", KEY_Y }, { "Z", KEY_Z }, { "0", KEY_0 }, { "1", KEY_1 }, { "2", KEY_2 }, { "3", KEY_3 }, { "4", KEY_4 }, { "5", KEY_5 }, { "6", KEY_6 }, { "7", KEY_7 }, { "8", KEY_8 }, { "9", KEY_9 }, { "ENTER", KEY_ENTER }, { "ESC", KEY_ESC }, { "BACKSPACE", KEY_BACKSPACE }, { "TAB", KEY_TAB }, { "SPACE", KEY_SPACE }, { "MINUS", KEY_MINUS }, { "EQUAL", KEY_EQUAL }, { "LEFTBRACE", KEY_LEFT_BRACE }, { "RIGHTBRACE", KEY_RIGHT_BRACE }, { "BACKSLASH", KEY_BACKSLASH }, { "SEMICOLON", KEY_SEMICOLON }, { "QUOTE", KEY_QUOTE }, { "TILDE", KEY_TILDE }, { "COMMA", KEY_COMMA }, { "PERIOD", KEY_PERIOD }, { "SLASH", KEY_SLASH }, { "CAPSLOCK", KEY_CAPS_LOCK }, { "F1", KEY_F1 }, { "F2", KEY_F2 }, { "F3", KEY_F3 }, { "F4", KEY_F4 }, { "F5", KEY_F5 }, { "F6", KEY_F6 }, { "F7", KEY_F7 }, { "F8", KEY_F8 }, { "F9", KEY_F9 }, { "F10", KEY_F10 }, { "F11", KEY_F11 }, { "F12", KEY_F12 }, { "PRINTSCREEN", KEY_PRINT }, { "SCROLLLOCK", KEY_SCROLL_LOCK }, { "PAUSE", KEY_PAUSE }, { "INSERT", KEY_INSERT }, { "HOME", KEY_HOME }, { "PAGEUP", KEY_PAGE_UP }, { "DELETE", KEY_DELETE }, { "END", KEY_END }, { "PAGEDOWN", KEY_PAGE_DOWN }, { "RIGHT", KEY_RIGHT_ARROW }, { "LEFT", KEY_LEFT_ARROW }, { "DOWN", KEY_DOWN_ARROW }, { "UP", KEY_UP_ARROW }, { "NUMLOCK", KEY_NUM_LOCK }, { "KPDIVIDE", KEYPAD_DIVIDE }, { "KPMULTIPLY", KEYPAD_MULTIPLY }, { "KPSUBTRACT", KEYPAD_SUBTRACT }, { "KPADD", KEYPAD_ADD }, { "KPDECIMAL", KEYPAD_DECIMAL }, { "KPENTER", KEYPAD_ENTER }, { "KP1", KEYPAD_1 }, { "KP2", KEYPAD_2 }, { "KP3", KEYPAD_3 }, { "KP4", KEYPAD_4 }, { "KP5", KEYPAD_5 }, { "KP6", KEYPAD_6 }, { "KP7", KEYPAD_7 }, { "KP8", KEYPAD_8 }, { "KP9", KEYPAD_9 }, { "KP0", KEYPAD_0 }, { "MENU", KEY_MENU }, { "LCTRL", KEY_LEFT_CTRL }, { "LSHIFT", KEY_LEFT_SHIFT }, { "LALT", KEY_LEFT_ALT }, { "LGUI", KEY_LEFT_GUI }, { "RCTRL", KEY_RIGHT_CTRL }, { "RSHIFT", KEY_RIGHT_SHIFT }, { "RALT", KEY_RIGHT_ALT }, { "RGUI", KEY_RIGHT_GUI }
};
const int KEY_MAP_SIZE = sizeof(KEY_MAP) / sizeof(KEY_MAP[0]);

struct MouseMap {
  const char* name;
  const uint8_t button;
};
const MouseMap MOUSE_MAP[] = {
  { "LEFT", MOUSE_LEFT }, { "RIGHT", MOUSE_RIGHT }, { "MIDDLE", MOUSE_MIDDLE }
};
const int MOUSE_MAP_SIZE = sizeof(MOUSE_MAP) / sizeof(MouseMap);

/* ---------- 3. 原函数（已去除所有 Serial.*） ---------- */
void handleMouseMove(String command) {
  int params[3];
  int idx = 5;
  for (int i = 0; i < 3; i++) {
    int nextIdx = command.indexOf(',', idx);
    if (nextIdx == -1) {
      if (i == 2) nextIdx = command.length();
      else return;  // 格式错误，直接丢弃
    }
    params[i] = command.substring(idx, nextIdx).toInt();
    idx = nextIdx + 1;
  }
  Mouse.move(params[0], params[1], params[2]);
}

void handleMouseButton(String command) {
  String actionStr = command.substring(10);
  int colonPos = actionStr.indexOf(':');
  if (colonPos == -1) return;
  String btnStr = actionStr.substring(0, colonPos);
  String act = actionStr.substring(colonPos + 1);
  uint8_t btn = MOUSE_MIDDLE;
  for (int i = 0; i < MOUSE_MAP_SIZE; i++) {
    if (btnStr == MOUSE_MAP[i].name) {
      btn = MOUSE_MAP[i].button;
      break;
    }
  }
  if (act == "PRESS") Mouse.press(btn);
  else if (act == "RELEASE") Mouse.release(btn);
  else if (act == "CLICK") Mouse.click(btn);
}

void handleKeyboardAction(String command) {
  String actionStr = command.substring(4);
  int colonPos = actionStr.indexOf(':');
  if (colonPos == -1) return;
  String keyStr = actionStr.substring(0, colonPos);
  String act = actionStr.substring(colonPos + 1);
  KeyboardKeycode key = KEY_A;
  for (int i = 0; i < KEY_MAP_SIZE; i++) {
    if (keyStr == KEY_MAP[i].name) {
      key = KEY_MAP[i].key;
      break;
    }
  }
  if (act == "PRESS") Keyboard.press(key);
  else if (act == "RELEASE") Keyboard.release(key);
  else if (act == "CLICK") {
    Keyboard.press(key);
    Keyboard.release(key);
  }
}

void handleKeyboardType(String command) {
  String text = command.substring(5);
  Keyboard.print(text);
}

void releaseAll() {
  Keyboard.releaseAll();
  Mouse.release(MOUSE_LEFT);
  Mouse.release(MOUSE_RIGHT);
  Mouse.release(MOUSE_MIDDLE);
}

/* ---------- 4. HID 接收 ---------- */
void hid_recv_task() {
  int len = RawHID.read();
  if (len <= 0) return;
  // 一次性读完整包
  String line = "";
  for (int i = 0; i < len; i++) {
    char c = hidReport[i];
    if (c == '\n') break;
    if (c != '\r') line += c;
  }
  line.trim();
  // 串口显示接收内容
  // SerialUSB.println("→ " + line);

  if (line.length()) {
    if (line.startsWith("MOVE:")) {
      handleMouseMove(line);
    } else if (line.startsWith("MOUSE_BTN:")) {
      handleMouseButton(line);
    } else if (line.startsWith("KEY:")) {
      handleKeyboardAction(line);
    } else if (line.startsWith("TYPE:")) {
      handleKeyboardType(line);
    } else if (line == "RELEASE_ALL") {
      releaseAll();
    }
  }

  // 丢弃同一包剩余字节，防止重读
  while (RawHID.read() > 0)
    ;
}

// 插入电脑后自动执行的命令（可自定义）
void executeOnConnect() {
  delay(1000);  // 等待系统识别设备
  Keyboard.press(KEY_LEFT_GUI);
  Keyboard.press('r');
  Keyboard.releaseAll();
  delay(500);
  Keyboard.print("ApexScriptStart");  // 👈 直接用文件名
  delay(50);
  Keyboard.press(KEY_LEFT_SHIFT);
  Keyboard.release(KEY_LEFT_SHIFT);
  delay(100);
  Keyboard.press(KEY_ENTER);
  Keyboard.releaseAll();
}

/* ---------- 5. setup / loop ---------- */
void setup() {
  RawHID.begin(hidReport, sizeof(hidReport));
  Keyboard.begin();
  Mouse.begin();
  // executeOnConnect();
}

void loop() {
  hid_recv_task();
}
