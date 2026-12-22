#include "InputConfig.h"
#include <windows.h>
#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdlib>
#include <fstream>
#include <sstream>
#include <vector>

namespace
{
    struct ActionEntry { GameAction action; const char* name; };
    struct KeyEntry { const char* name; int code; };
    struct MouseEntry { const char* name; InputValidation::Mouse button; };
    struct GamepadEntry { const char* name; InputValidation::GamepadInput input; };
	// --- アクションを統一して扱う列挙型の文字列変換テーブル ---
    static const ActionEntry kActionTable[] =
    {
        { GameAction::MoveForward,  "MoveForward"  },
        { GameAction::MoveBackward, "MoveBackward" },
        { GameAction::MoveLeft,     "MoveLeft"     },
        { GameAction::MoveRight,    "MoveRight"    },
        { GameAction::Attack,       "Attack"       },
        { GameAction::Evade,        "Evade"        },
        { GameAction::Jump,         "Jump"         },
        { GameAction::Special,      "Special"      },
        { GameAction::GunAttack,    "GunAttack"    },
        { GameAction::CameraUp,     "CameraUp"     },
        { GameAction::CameraDown,   "CameraDown"   },
        { GameAction::CameraLeft,   "CameraLeft"   },
        { GameAction::CameraRight,  "CameraRight"  }
    };
	// --- キーコードを統一して扱う列挙型の文字列変換テーブル ---
    static const KeyEntry kKeyTable[] =
    {
        { "NONE", -1 },
        { "A", KEY_INPUT_A }, { "B", KEY_INPUT_B }, { "C", KEY_INPUT_C },
        { "D", KEY_INPUT_D }, { "E", KEY_INPUT_E }, { "F", KEY_INPUT_F },
        { "G", KEY_INPUT_G }, { "H", KEY_INPUT_H }, { "I", KEY_INPUT_I },
        { "J", KEY_INPUT_J }, { "K", KEY_INPUT_K }, { "L", KEY_INPUT_L },
        { "M", KEY_INPUT_M }, { "N", KEY_INPUT_N }, { "O", KEY_INPUT_O },
        { "P", KEY_INPUT_P }, { "Q", KEY_INPUT_Q }, { "R", KEY_INPUT_R },
        { "S", KEY_INPUT_S }, { "T", KEY_INPUT_T }, { "U", KEY_INPUT_U },
        { "V", KEY_INPUT_V }, { "W", KEY_INPUT_W }, { "X", KEY_INPUT_X },
        { "Y", KEY_INPUT_Y }, { "Z", KEY_INPUT_Z },
        { "0", KEY_INPUT_0 }, { "1", KEY_INPUT_1 }, { "2", KEY_INPUT_2 },
        { "3", KEY_INPUT_3 }, { "4", KEY_INPUT_4 }, { "5", KEY_INPUT_5 },
        { "6", KEY_INPUT_6 }, { "7", KEY_INPUT_7 }, { "8", KEY_INPUT_8 },
        { "9", KEY_INPUT_9 },
        { "NUMPAD0", KEY_INPUT_NUMPAD0 }, { "NUMPAD1", KEY_INPUT_NUMPAD1 },
        { "NUMPAD2", KEY_INPUT_NUMPAD2 }, { "NUMPAD3", KEY_INPUT_NUMPAD3 },
        { "NUMPAD4", KEY_INPUT_NUMPAD4 }, { "NUMPAD5", KEY_INPUT_NUMPAD5 },
        { "NUMPAD6", KEY_INPUT_NUMPAD6 }, { "NUMPAD7", KEY_INPUT_NUMPAD7 },
        { "NUMPAD8", KEY_INPUT_NUMPAD8 }, { "NUMPAD9", KEY_INPUT_NUMPAD9 },
        { "SPACE",  KEY_INPUT_SPACE },
        { "ENTER",  KEY_INPUT_RETURN },   { "RETURN",    KEY_INPUT_RETURN },
        { "ESC",    KEY_INPUT_ESCAPE },   { "ESCAPE",    KEY_INPUT_ESCAPE },
        { "TAB",    KEY_INPUT_TAB },
        { "BACK",   KEY_INPUT_BACK },     { "BACKSPACE", KEY_INPUT_BACK },
        { "LSHIFT", KEY_INPUT_LSHIFT },   { "RSHIFT",    KEY_INPUT_RSHIFT },
        { "LCTRL",  KEY_INPUT_LCONTROL }, { "LCONTROL",  KEY_INPUT_LCONTROL },
        { "RCTRL",  KEY_INPUT_RCONTROL }, { "RCONTROL",  KEY_INPUT_RCONTROL },
        { "LALT",   KEY_INPUT_LALT },     { "RALT",      KEY_INPUT_RALT },
        { "UP",     KEY_INPUT_UP },       { "DOWN",      KEY_INPUT_DOWN },
        { "LEFT",   KEY_INPUT_LEFT },     { "RIGHT",     KEY_INPUT_RIGHT },
        { "INSERT", KEY_INPUT_INSERT },   { "HOME",      KEY_INPUT_HOME },
        { "END",    KEY_INPUT_END },      { "PGUP",      KEY_INPUT_PGUP },
        { "PGDN",   KEY_INPUT_PGDN },
        { "MINUS",  KEY_INPUT_MINUS },    { "COMMA",     KEY_INPUT_COMMA },
        { "PERIOD", KEY_INPUT_PERIOD },   { "SLASH",     KEY_INPUT_SLASH },
        { "F1",  KEY_INPUT_F1 },  { "F2",  KEY_INPUT_F2 },  { "F3",  KEY_INPUT_F3 },
        { "F4",  KEY_INPUT_F4 },  { "F5",  KEY_INPUT_F5 },  { "F6",  KEY_INPUT_F6 },
        { "F7",  KEY_INPUT_F7 },  { "F8",  KEY_INPUT_F8 },  { "F9",  KEY_INPUT_F9 },
        { "F10", KEY_INPUT_F10 }, { "F11", KEY_INPUT_F11 }, { "F12", KEY_INPUT_F12 }
    };
	// --- マウスボタンを統一して扱う列挙型の文字列変換テーブル ---
    static const MouseEntry kMouseTable[] =
    {
        { "NONE",   InputValidation::Mouse::None   },
        { "LEFT",   InputValidation::Mouse::Left   },
        { "RIGHT",  InputValidation::Mouse::Right  },
        { "MIDDLE", InputValidation::Mouse::Middle }
    };
	// --- XInput のボタンとトリガー（LT/RT）を統一して扱う列挙型の文字列変換テーブル ---
    static const GamepadEntry kGamepadTable[] =
    {
        { "NONE",       InputValidation::GamepadInput::None },
        { "A",          InputValidation::GamepadInput::A },
        { "B",          InputValidation::GamepadInput::B },
        { "X",          InputValidation::GamepadInput::X },
        { "Y",          InputValidation::GamepadInput::Y },
        { "LB",         InputValidation::GamepadInput::LeftShoulder },
        { "LSHOULDER",  InputValidation::GamepadInput::LeftShoulder },
        { "RB",         InputValidation::GamepadInput::RightShoulder },
        { "RSHOULDER",  InputValidation::GamepadInput::RightShoulder },
        { "LT",         InputValidation::GamepadInput::LeftTrigger },
        { "LTRIGGER",   InputValidation::GamepadInput::LeftTrigger },
        { "RT",         InputValidation::GamepadInput::RightTrigger },
        { "RTRIGGER",   InputValidation::GamepadInput::RightTrigger },
        { "START",      InputValidation::GamepadInput::Start },
        { "BACK",       InputValidation::GamepadInput::Back },
        { "LSTICK",     InputValidation::GamepadInput::LeftThumb },
        { "LTHUMB",     InputValidation::GamepadInput::LeftThumb },
        { "RSTICK",     InputValidation::GamepadInput::RightThumb },
        { "RTHUMB",     InputValidation::GamepadInput::RightThumb },
        { "DPAD_UP",    InputValidation::GamepadInput::DpadUp },
        { "DPAD_DOWN",  InputValidation::GamepadInput::DpadDown },
        { "DPAD_LEFT",  InputValidation::GamepadInput::DpadLeft },
        { "DPAD_RIGHT", InputValidation::GamepadInput::DpadRight }
    };
	// --- ユーティリティ関数 ---
	// 実行ファイルのディレクトリを取得する
    std::string GetExecutableDir()
    {
        char exePath[MAX_PATH]{};
        DWORD len = GetModuleFileNameA(nullptr, exePath, MAX_PATH);
        if (len == 0 || len >= MAX_PATH)
        {
            return "";
        }
        std::string dir(exePath, len);
        size_t pos = dir.find_last_of("\\/");
        return (pos != std::string::npos) ? dir.substr(0, pos + 1) : "";
    }
	// 文字列の前後の空白を削除する
    std::string Trim(const std::string& s)
    {
        size_t start = 0;
        while (start < s.size() && std::isspace(static_cast<unsigned char>(s[start]))) ++start;
        size_t end = s.size();
        while (end > start && std::isspace(static_cast<unsigned char>(s[end - 1]))) --end;
        return s.substr(start, end - start);
    }

    std::string ToUpper(std::string s)
    {
        std::transform(s.begin(), s.end(), s.begin(),
            [](unsigned char c) { return static_cast<char>(std::toupper(c)); });
        return s;
    }

    std::string ToLower(std::string s)
    {
        std::transform(s.begin(), s.end(), s.begin(),
            [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
        return s;
    }

    void StripUtf8Bom(std::string& content)
    {
        if (content.size() >= 3 &&
            static_cast<unsigned char>(content[0]) == 0xEF &&
            static_cast<unsigned char>(content[1]) == 0xBB &&
            static_cast<unsigned char>(content[2]) == 0xBF)
        {
            content.erase(0, 3);
        }
    }

    bool TryParseAction(const std::string& raw, GameAction& outAction)
    {
        std::string key = ToUpper(Trim(raw));
        for (const auto& entry : kActionTable)
        {
            if (key == ToUpper(entry.name)) { outAction = entry.action; return true; }
        }
        return false;
    }

    bool TryParseKeyCode(const std::string& raw, int& outCode)
    {
        std::string name = ToUpper(Trim(raw));
        if (name.empty()) { outCode = -1; return true; }
        if (name.rfind("KEY_INPUT_", 0) == 0) name = name.substr(10);
        else if (name.rfind("KEY_", 0) == 0)  name = name.substr(4);

        for (const auto& entry : kKeyTable)
        {
            if (name == entry.name) { outCode = entry.code; return true; }
        }
        return false;
    }

    bool TryParseMouse(const std::string& raw, InputValidation::Mouse& outButton)
    {
        std::string name = ToUpper(Trim(raw));
        if (name.empty()) { outButton = InputValidation::Mouse::None; return true; }
        if (name.rfind("MOUSE_INPUT_", 0) == 0) name = name.substr(12);
        else if (name.rfind("MOUSE_", 0) == 0)  name = name.substr(6);

        for (const auto& entry : kMouseTable)
        {
            if (name == entry.name) { outButton = entry.button; return true; }
        }
        return false;
    }

    bool TryParseGamepad(const std::string& raw, InputValidation::GamepadInput& outInput)
    {
        std::string name = ToUpper(Trim(raw));
        if (name.empty()) { outInput = InputValidation::GamepadInput::None; return true; }
        if (name.rfind("XINPUT_BUTTON_", 0) == 0) name = name.substr(14);
        else if (name.rfind("PAD_", 0) == 0)      name = name.substr(4);

        for (const auto& entry : kGamepadTable)
        {
            if (name == entry.name) { outInput = entry.input; return true; }
        }
        return false;
    }

    bool TryParseFloat(const std::string& raw, float& outValue)
    {
        std::string s = Trim(raw);
        if (s.empty()) return false;
        char* end = nullptr;
        float val = std::strtof(s.c_str(), &end);
        if (end == s.c_str() || *end != '\0' || !std::isfinite(val))
        {
            return false;
        }
        outValue = val;
        return true;
    }

    bool TryParseBool(const std::string& raw, bool& outValue)
    {
        std::string s = ToLower(Trim(raw));
        if (s == "true" || s == "1" || s == "yes" || s == "on") { outValue = true;  return true; }
        if (s == "false" || s == "0" || s == "no" || s == "off") { outValue = false; return true; }
        return false;
    }

    void ApplyField(ActionBinding& binding, const std::string& fieldName, const std::string& rawValue, std::string& warningOut)
    {
        std::string field = ToLower(Trim(fieldName));
        if (field == "keyboard" || field == "key")
        {
            int code = -1;
            if (TryParseKeyCode(rawValue, code)) binding.keyCode = code;
            else warningOut += "Unknown key:" + rawValue + " ";
        }
        else if (field == "mouse")
        {
            InputValidation::Mouse btn = InputValidation::Mouse::None;
            if (TryParseMouse(rawValue, btn)) binding.mouseButton = btn;
            else warningOut += "Unknown mouse:" + rawValue + " ";
        }
        else if (field == "gamepad" || field == "controller" || field == "xbox")
        {
            InputValidation::GamepadInput pad = InputValidation::GamepadInput::None;
            if (TryParseGamepad(rawValue, pad)) binding.gamepad = pad;
            else warningOut += "Unknown pad:" + rawValue + " ";
        }
    }

    void ApplyCameraField(CameraSettings& cam, const std::string& fieldName, const std::string& rawValue, std::string& warningOut)
    {
        std::string field = ToLower(Trim(fieldName));
        float fVal = 0.0f;
        bool bVal = false;

        if (field == "mousesensitivity" || field == "mousesens")
        {
            if (TryParseFloat(rawValue, fVal))
                cam.mouseSensitivity = (std::max)(0.0f, (std::min)(0.1f, fVal));
            else
                warningOut += "Invalid mouseSensitivity:" + rawValue + " ";
        }
        else if (field == "sticksensitivity" || field == "sticksens")
        {
            if (TryParseFloat(rawValue, fVal))
                cam.stickSensitivity = (std::max)(0.0f, (std::min)(0.5f, fVal));
            else
                warningOut += "Invalid stickSensitivity:" + rawValue + " ";
        }
        else if (field == "stickdeadzone" || field == "deadzone")
        {
            if (TryParseFloat(rawValue, fVal))
                cam.stickDeadzone = (std::max)(0.0f, (std::min)(0.95f, fVal));
            else
                warningOut += "Invalid stickDeadzone:" + rawValue + " ";
        }
        else if (field == "keysensitivity" || field == "keysens")
        {
            if (TryParseFloat(rawValue, fVal))
                cam.keySensitivity = (std::max)(0.0f, (std::min)(0.5f, fVal));
            else
                warningOut += "Invalid keySensitivity:" + rawValue + " ";
        }
        else if (field == "invertx")
        {
            if (TryParseBool(rawValue, bVal)) cam.invertX = bVal;
            else warningOut += "Invalid invertX:" + rawValue + " ";
        }
        else if (field == "inverty")
        {
            if (TryParseBool(rawValue, bVal)) cam.invertY = bVal;
            else warningOut += "Invalid invertY:" + rawValue + " ";
        }
        else
        {
            warningOut += "Unknown camera field:" + fieldName + " ";
        }
    }

    void SkipWs(const std::string& text, size_t& pos)
    {
        while (pos < text.size() && std::isspace(static_cast<unsigned char>(text[pos]))) ++pos;
    }

    bool ConsumeChar(const std::string& text, size_t& pos, char expected)
    {
        SkipWs(text, pos);
        if (pos < text.size() && text[pos] == expected) { ++pos; return true; }
        return false;
    }

    bool ReadJsonString(const std::string& text, size_t& pos, std::string& out)
    {
        SkipWs(text, pos);
        if (pos >= text.size() || text[pos] != '"') return false;
        ++pos;

        out.clear();
        while (pos < text.size())
        {
            char c = text[pos++];
            if (c == '\\')
            {
                if (pos >= text.size()) return false;
                out.push_back(text[pos++]);
            }
            else if (c == '"')
            {
                return true;
            }
            else
            {
                out.push_back(c);
            }
        }
        return false;
    }

    // 文字列 ("...") と数値・真偽値 (0.002 / false) の両方を読む
    bool ReadJsonScalar(const std::string& text, size_t& pos, std::string& out)
    {
        SkipWs(text, pos);
        if (pos >= text.size()) return false;
        if (text[pos] == '"') return ReadJsonString(text, pos, out);

        size_t start = pos;
        while (pos < text.size())
        {
            char c = text[pos];
            if (c == ',' || c == '}' || std::isspace(static_cast<unsigned char>(c))) break;
            ++pos;
        }
        if (pos == start) return false;
        out = text.substr(start, pos - start);
        return true;
    }

    std::vector<std::string> SplitCsvLine(const std::string& line)
    {
        std::vector<std::string> result;
        std::string field;
        bool inQuotes = false;

        for (char c : line)
        {
            if (c == '"') inQuotes = !inQuotes;
            else if (c == ',' && !inQuotes) { result.push_back(Trim(field)); field.clear(); }
            else field.push_back(c);
        }
        result.push_back(Trim(field));
        return result;
    }

    std::string GetExtensionLower(const std::string& path)
    {
        size_t dot = path.find_last_of('.');
        if (dot == std::string::npos) return "";
        return ToLower(path.substr(dot));
    }
}

const char* InputConfig::GetDefaultPath(ConfigFormat format)
{
    static const std::string jsonPath = GetExecutableDir() + "controls.json";
    static const std::string csvPath = GetExecutableDir() + "controls.csv";
    return (format == ConfigFormat::Csv) ? csvPath.c_str() : jsonPath.c_str();
}

const char* InputConfig::ActionToString(GameAction action)
{
    for (const auto& entry : kActionTable)
    {
        if (entry.action == action) return entry.name;
    }
    return "";
}

const char* InputConfig::KeyCodeToString(int code)
{
    for (const auto& entry : kKeyTable)
    {
        if (entry.code == code) return entry.name;
    }
    return "NONE";
}

const char* InputConfig::MouseToString(InputValidation::Mouse button)
{
    for (const auto& entry : kMouseTable)
    {
        if (entry.button == button) return entry.name;
    }
    return "NONE";
}

const char* InputConfig::GamepadToString(InputValidation::GamepadInput input)
{
    for (const auto& entry : kGamepadTable)
    {
        if (entry.input == input) return entry.name;
    }
    return "NONE";
}

bool InputConfig::IsSupportedKeyCode(int keyCode)
{
    if (keyCode < 0) return false;
    for (const auto& entry : kKeyTable)
    {
        if (entry.code == keyCode) return true;
    }
    return false;
}

InputConfig::InputConfig()
{
    ResetToDefault();
}

void InputConfig::ResetToDefault()
{
    using Mouse = InputValidation::Mouse;
    using Pad = InputValidation::GamepadInput;

    bindings[static_cast<size_t>(GameAction::MoveForward)] = { KEY_INPUT_W,      Mouse::None,   Pad::None };
    bindings[static_cast<size_t>(GameAction::MoveBackward)] = { KEY_INPUT_S,      Mouse::None,   Pad::None };
    bindings[static_cast<size_t>(GameAction::MoveLeft)] = { KEY_INPUT_A,      Mouse::None,   Pad::None };
    bindings[static_cast<size_t>(GameAction::MoveRight)] = { KEY_INPUT_D,      Mouse::None,   Pad::None };
    bindings[static_cast<size_t>(GameAction::Attack)] = { KEY_INPUT_Q,      Mouse::Left,   Pad::X };
    bindings[static_cast<size_t>(GameAction::Evade)] = { KEY_INPUT_K,      Mouse::None,  Pad::B };
    bindings[static_cast<size_t>(GameAction::Jump)] = { KEY_INPUT_SPACE,  Mouse::None,   Pad::A };
    bindings[static_cast<size_t>(GameAction::Special)] = { KEY_INPUT_LSHIFT, Mouse::None,   Pad::Y };
    bindings[static_cast<size_t>(GameAction::GunAttack)] = { KEY_INPUT_E,      Mouse::Right, Pad::RightTrigger };
    bindings[static_cast<size_t>(GameAction::CameraUp)] = { -1,               Mouse::None,   Pad::None };
    bindings[static_cast<size_t>(GameAction::CameraDown)] = { -1,               Mouse::None,   Pad::None };
    bindings[static_cast<size_t>(GameAction::CameraLeft)] = { -1,               Mouse::None,   Pad::None };
    bindings[static_cast<size_t>(GameAction::CameraRight)] = { -1,               Mouse::None,   Pad::None };

    cameraSettings = CameraSettings{};
    lastError.clear();
}

bool InputConfig::SaveToFile(const std::string& filePath)
{
    std::string ext = GetExtensionLower(filePath);
    if (ext == ".json") return SaveToJson(filePath);
    if (ext == ".csv")  return SaveToCsv(filePath);

    lastError = "Unsupported extension (use .json or .csv)";
    return false;
}

bool InputConfig::LoadFromFile(const std::string& filePath)
{
    std::string ext = GetExtensionLower(filePath);
    if (ext == ".json") return LoadFromJson(filePath);
    if (ext == ".csv")  return LoadFromCsv(filePath);

    lastError = "Unsupported extension (use .json or .csv)";
    return false;
}

bool InputConfig::SaveToJson(const std::string& filePath)
{
    std::ofstream ofs(filePath);
    if (!ofs.is_open())
    {
        lastError = "Failed to open for writing: " + filePath;
        return false;
    }

    ofs << "{\n";
    for (size_t i = 0; i < static_cast<size_t>(GameAction::Count); ++i)
    {
        const GameAction action = static_cast<GameAction>(i);
        const ActionBinding& b = bindings[i];

        ofs << "  \"" << ActionToString(action) << "\": {\n"
            << "    \"keyboard\": \"" << KeyCodeToString(b.keyCode) << "\",\n"
            << "    \"mouse\": \"" << MouseToString(b.mouseButton) << "\",\n"
            << "    \"gamepad\": \"" << GamepadToString(b.gamepad) << "\"\n"
            << "  },\n";
    }

    ofs << "  \"Camera\": {\n"
        << "    \"mouseSensitivity\": " << cameraSettings.mouseSensitivity << ",\n"
        << "    \"stickSensitivity\": " << cameraSettings.stickSensitivity << ",\n"
        << "    \"stickDeadzone\": " << cameraSettings.stickDeadzone << ",\n"
        << "    \"keySensitivity\": " << cameraSettings.keySensitivity << ",\n"
        << "    \"invertX\": " << (cameraSettings.invertX ? "true" : "false") << ",\n"
        << "    \"invertY\": " << (cameraSettings.invertY ? "true" : "false") << "\n"
        << "  }\n";
    ofs << "}\n";

    ofs.flush();
    if (!ofs)
    {
        lastError = "Failed to write file: " + filePath;
        return false;
    }

    lastError.clear();
    return true;
}

bool InputConfig::LoadFromJson(const std::string& filePath)
{
    std::ifstream ifs(filePath);
    if (!ifs.is_open())
    {
        lastError = "File not found: " + filePath;
        return false;
    }

    std::stringstream buffer;
    buffer << ifs.rdbuf();
    std::string text = buffer.str();
    StripUtf8Bom(text);

    auto tempBindings = bindings;
    auto tempCamera = cameraSettings;
    std::string warnings;
    bool loadedAny = false;
    size_t pos = 0;

    if (!ConsumeChar(text, pos, '{'))
    {
        lastError = "JSON syntax error: expected '{'";
        return false;
    }

    while (true)
    {
        SkipWs(text, pos);
        if (ConsumeChar(text, pos, '}')) break;

        std::string sectionName;
        if (!ReadJsonString(text, pos, sectionName) || !ConsumeChar(text, pos, ':') || !ConsumeChar(text, pos, '{'))
        {
            lastError = "JSON syntax error near section entry";
            return false;
        }

        const std::string upperName = ToUpper(Trim(sectionName));
        const bool isCameraSection = (upperName == "CAMERA" || upperName == "CAMERASETTINGS");

        GameAction action{};
        const bool validAction = !isCameraSection && TryParseAction(sectionName, action);
        if (!isCameraSection && !validAction)
        {
            warnings += "Unknown action:" + sectionName + " ";
        }

        while (true)
        {
            SkipWs(text, pos);
            if (ConsumeChar(text, pos, '}')) break;

            std::string fieldName;
            std::string fieldValue;
            if (!ReadJsonString(text, pos, fieldName) ||
                !ConsumeChar(text, pos, ':') ||
                !ReadJsonScalar(text, pos, fieldValue))
            {
                lastError = "JSON syntax error in: " + sectionName;
                return false;
            }

            if (isCameraSection)
            {
                ApplyCameraField(tempCamera, fieldName, fieldValue, warnings);
                loadedAny = true;
            }
            else if (validAction)
            {
                ApplyField(tempBindings[static_cast<size_t>(action)], fieldName, fieldValue, warnings);
                loadedAny = true;
            }

            if (ConsumeChar(text, pos, ',')) continue;
            if (ConsumeChar(text, pos, '}')) break;

            lastError = "JSON syntax error: expected ',' or '}'";
            return false;
        }

        if (ConsumeChar(text, pos, ',')) continue;
        if (ConsumeChar(text, pos, '}')) break;

        lastError = "JSON syntax error at root";
        return false;
    }

    if (!loadedAny)
    {
        lastError = "No valid bindings found in " + filePath;
        return false;
    }

    bindings = tempBindings;
    cameraSettings = tempCamera;
    lastError = warnings;
    return true;
}

bool InputConfig::SaveToCsv(const std::string& filePath)
{
    std::ofstream ofs(filePath);
    if (!ofs.is_open())
    {
        lastError = "Failed to open for writing: " + filePath;
        return false;
    }

    ofs << "action,keyboard,mouse,gamepad\n";
    for (size_t i = 0; i < static_cast<size_t>(GameAction::Count); ++i)
    {
        const GameAction action = static_cast<GameAction>(i);
        const ActionBinding& b = bindings[i];

        ofs << ActionToString(action) << ","
            << KeyCodeToString(b.keyCode) << ","
            << MouseToString(b.mouseButton) << ","
            << GamepadToString(b.gamepad) << "\n";
    }

    ofs << "Camera,mouseSensitivity," << cameraSettings.mouseSensitivity << ",\n"
        << "Camera,stickSensitivity," << cameraSettings.stickSensitivity << ",\n"
        << "Camera,stickDeadzone," << cameraSettings.stickDeadzone << ",\n"
        << "Camera,keySensitivity," << cameraSettings.keySensitivity << ",\n"
        << "Camera,invertX," << (cameraSettings.invertX ? "true" : "false") << ",\n"
        << "Camera,invertY," << (cameraSettings.invertY ? "true" : "false") << "\n";

    ofs.flush();
    if (!ofs)
    {
        lastError = "Failed to write file: " + filePath;
        return false;
    }

    lastError.clear();
    return true;
}

bool InputConfig::LoadFromCsv(const std::string& filePath)
{
    std::ifstream ifs(filePath);
    if (!ifs.is_open())
    {
        lastError = "File not found: " + filePath;
        return false;
    }

    auto tempBindings = bindings;
    auto tempCamera = cameraSettings;
    std::string warnings;
    bool loadedAny = false;
    bool isFirstLine = true;
    std::string line;

    while (std::getline(ifs, line))
    {
        if (isFirstLine) { StripUtf8Bom(line); isFirstLine = false; }
        if (!line.empty() && line.back() == '\r') line.pop_back();

        std::string trimmed = Trim(line);
        if (trimmed.empty() || trimmed[0] == '#') continue;

        auto cols = SplitCsvLine(trimmed);
        if (cols.empty()) continue;

        const std::string firstCol = ToUpper(cols[0]);
        if (firstCol == "ACTION") continue;

        if (firstCol == "CAMERA" || firstCol == "CAMERASETTINGS")
        {
            if (cols.size() >= 3)
            {
                ApplyCameraField(tempCamera, cols[1], cols[2], warnings);
                loadedAny = true;
            }
            else
            {
                warnings += "Invalid Camera row ";
            }
            continue;
        }

        GameAction action{};
        if (!TryParseAction(cols[0], action))
        {
            warnings += "Unknown action:" + cols[0] + " ";
            continue;
        }

        ActionBinding& target = tempBindings[static_cast<size_t>(action)];
        if (cols.size() >= 2) ApplyField(target, "keyboard", cols[1], warnings);
        if (cols.size() >= 3) ApplyField(target, "mouse", cols[2], warnings);
        if (cols.size() >= 4) ApplyField(target, "gamepad", cols[3], warnings);
        loadedAny = true;
    }

    if (!loadedAny)
    {
        lastError = "No valid bindings found in " + filePath;
        return false;
    }

    bindings = tempBindings;
    cameraSettings = tempCamera;
    lastError = warnings;
    return true;
}

bool InputConfig::LoadOrCreateDefault(const std::string& filePath)
{
    std::ifstream check(filePath);
    if (check.good())
    {
        check.close();
        return LoadFromFile(filePath);
    }
    return SaveToFile(filePath);
}

bool InputConfig::IsActionPressed(GameAction action, const InputValidation& input) const
{
    size_t idx = static_cast<size_t>(action);
    if (idx >= bindings.size()) return false;
    const ActionBinding& b = bindings[idx];
    return input.IsKeyPressed(b.keyCode) ||
        input.IsMousePressed(b.mouseButton) ||
        input.IsGamepadPressed(b.gamepad);
}

bool InputConfig::IsActionTrigger(GameAction action, const InputValidation& input) const
{
    size_t idx = static_cast<size_t>(action);
    if (idx >= bindings.size()) return false;
    const ActionBinding& b = bindings[idx];
    return input.IsKeyTrigger(b.keyCode) ||
        input.IsMouseTrigger(b.mouseButton) ||
        input.IsGamepadTrigger(b.gamepad);
}

bool InputConfig::IsActionReleased(GameAction action, const InputValidation& input) const
{
    size_t idx = static_cast<size_t>(action);
    if (idx >= bindings.size()) return false;
    const ActionBinding& b = bindings[idx];
    return input.IsKeyReleased(b.keyCode) ||
        input.IsMouseReleased(b.mouseButton) ||
        input.IsGamepadReleased(b.gamepad);
}

const ActionBinding& InputConfig::GetBinding(GameAction action) const
{
    static const ActionBinding kEmptyBinding{};
    size_t idx = static_cast<size_t>(action);
    if (idx >= bindings.size()) return kEmptyBinding;
    return bindings[idx];
}

void InputConfig::SetBinding(GameAction action, const ActionBinding& binding)
{
    size_t idx = static_cast<size_t>(action);
    if (idx < bindings.size()) bindings[idx] = binding;
}

void InputConfig::SetKeyBinding(GameAction action, int keyCode)
{
    size_t idx = static_cast<size_t>(action);
    if (idx < bindings.size()) bindings[idx].keyCode = keyCode;
}

void InputConfig::SetMouseBinding(GameAction action, InputValidation::Mouse button)
{
    size_t idx = static_cast<size_t>(action);
    if (idx < bindings.size()) bindings[idx].mouseButton = button;
}

void InputConfig::SetGamepadBinding(GameAction action, InputValidation::GamepadInput pad)
{
    size_t idx = static_cast<size_t>(action);
    if (idx < bindings.size()) bindings[idx].gamepad = pad;
}