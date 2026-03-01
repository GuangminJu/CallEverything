# CallEverything

一个 Unreal Engine 插件，允许在 Blueprint 中通过字符串路径动态调用任意对象的函数。

## 功能

- **CallObjectFunction** — 通过对象路径字符串和函数名，动态调用指定对象上的 UFUNCTION
- **CallStaticFunction** — 通过函数路径或函数名调用静态函数
- **CallObjectFunctionByObject** — 直接传入 UObject 指针并调用指定函数
- **GetObjectByPath** — 通过路径字符串获取 UObject 实例
- **ListAllObjectPaths** — 搜索并列出所有匹配的对象路径
- **GetObjectFunctionInfos** — 获取指定类的所有函数信息（函数名、参数类型、返回值）

## 安装

1. 将插件文件夹复制到项目的 `Plugins/` 目录
2. 重新生成项目文件（右键 `.uproject` → Generate Visual Studio project files）
3. 编译项目
4. 在编辑器中启用插件：Edit → Plugins → 搜索 CallEverything → 勾选启用

## 使用示例

### Blueprint 中调用任意对象函数

```
Target Object Path: /Game/Maps/MainLevel.MainLevel:PersistentLevel.MyActor_0
Function Name: MyCustomFunction
Params: [参数1, 参数2]
```

返回 `FCallFunctionResult`：
- `ReturnValue` — 函数返回值（字符串形式）
- `Called` — 是否成功调用
- `Error` — 错误信息（如果有）

## 支持的 UE 版本

- Unreal Engine 5.x

## 许可

MIT License
