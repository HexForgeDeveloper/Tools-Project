# Руководство по плагинам ToolsProject

[English](Plugins.md) | **Русский**

[Вернуться к обзору репозитория](../README.ru.md)

![Рабочая область ToolsProject в редакторе](Images/ToolsProjectImage.jpg)

ToolsProject — рабочая среда инструментов редактора Unreal Engine. Девять основных плагинов охватывают создание C++-классов, аудит контента, управление Data Assets, организацию сцены, запись производительности, обработку текстур, редактирование, валидацию и организацию графов. IntelligentViewport — экспериментальный плагин для UE 5.8.

## Обзор

| Плагин | Назначение | Полная документация |
| --- | --- | --- |
| CppTemplateGenerator | Нативные подклассы и обычные классы C++ из меню Tools. | [README](../Plugins/CppTemplateGenerator/README.ru.md) |
| ContentBrowserToolkit | Фильтры Content Browser, связи ассетов, аудит папок и предварительный просмотр миграции. | [README](../Plugins/ContentBrowserToolkit/README.ru.md) |
| DataAssetManager | Просмотр, массовое редактирование, валидация, сравнение Data Assets и анализ ссылок. | [README](../Plugins/DataAssetManager/README.ru.md) |
| OutlinerToolkit | Столбцы акторов, фильтры, пакетные операции и аудит сцены. | [README](../Plugins/OutlinerToolkit/README.ru.md) |
| PerformanceInspector | Графики времени, запись игровых сеансов, маркеры, бюджеты и отчёты. | [README](../Plugins/PerformanceInspector/PerformanceInspector/README.ru.md) |
| TextureChannelPacker | Упаковка, переупаковка, распаковка, preview и сохранение пресетов каналов текстур. | [README](../Plugins/TextureChannelPacker/README.ru.md) |
| UNotepad | Редактирование кода, текста, JSON, CSV и Verse в закрепляемой вкладке. | [README](../Plugins/UNotepad/README.ru.md) |
| ValidatorX | Панель валидации Blueprint и Material с поиском. | [README](../Plugins/ValidatorX/README.ru.md) |
| WireBundle | Пучки нативных reroute, правка формы, выравнивание, сворачивание и обход препятствий. | [README](../Plugins/WireBundle/README.ru.md) |
| IntelligentViewport (экспериментальный) | Поиск загруженных акторов по имени, тегу, компоненту или материалу; выделение и фокусировка. | [README](../Plugins/IntelligentViewport/README.ru.md) |

## Требования и установка

- Используйте `5.5` для Unreal Engine 5.5 или `5.8` для Unreal Engine 5.8. Основная ветка разработки `main` использует UE 5.8.
- Для проверенных сборок редактора необходимы Windows x64, соответствующая установка движка, Visual Studio C++ toolchain и Windows SDK. В CI для UE 5.8 выбран MSVC `14.50.35717`.
- Сгенерируйте файлы проекта для `ToolsProject.uproject` и соберите `ToolsProjectEditor` в Development Editor. Для отдельных плагинов скопируйте всю папку в каталог `Plugins` принимающего проекта и пересоберите его Editor target.

См. [быстрый старт](../README.ru.md#быстрый-старт) и README плагина для установки и ограничений по версиям движка/платформам.

## Модули проекта

| Модуль | Тип |
| --- | --- |
| `ToolsProject` | Runtime-модуль проекта |
| `ToolsProjectEditor` | Editor-модуль проекта |
| `CppTemplateGenerator`, `ContentBrowserToolkit`, `DataAssetManager`, `OutlinerToolkit`, `TextureChannelPacker`, `UNotepad`, `ValidatorX`, `WireBundle` | Editor-модули плагинов |
| `PerformanceInspectorRuntime` | Модуль runtime-записи |
| `PerformanceInspectorEditor` | Панель редактора и интеграция PIE |
| `IntelligentViewport` | Экспериментальный Editor-модуль |

Тестовые модули перечислены ниже. Полные инструкции по каждому плагину поддерживаются в его README, чтобы исключить противоречия в документации.

## Технический справочник

### OutlinerToolkit

Идентификаторы столбцов: `HiddenInGame`, `ActorLock`, `SimulatePhysics`, `SetMobility`, `Tick`, `CastShadows`, `Nanite`, `NaniteKeepTrianglePercent`, `CollisionPreset`, `GenerateOverlapEvents`, `CustomDepth`, `CustomDepthStencil`, `ActorTags`.

Критерии аудита: `TickEnabled`, `NoFolder`, `EditorOnly`, `TooManyComponents`, `BadActorScale`, `BadComponentScale`, `PhysicsEnabled`, `InvalidPhysicsMobility`, `OverlapEvents`, `MovableShadows`, `InvalidStaticMesh`, `InvalidMaterials`, `TooManyMaterials`. Фильтруйте по серьёзности и типу проблемы, изучайте детали акторов, применяйте доступные исправления или сохраняйте игнорируемые замечания.

### PerformanceInspector

График реального времени поддерживает 100, 300 и 1000 замеров, видимость отдельных метрик, автоматическое масштабирование и бюджеты 60/30 FPS либо без ограничения. Runtime-подсистема `UPerformanceCaptureSubsystem` записывает сеансы, добавляет категоризированные маркеры событий, возвращает `FPerformanceCaptureReport` и определяет доминирующее узкое место: CPU Game, CPU Render, CPU RHI, GPU или Unknown. Используйте Blueprint-функции `UPerformanceCaptureBlueprintLibrary` или подсистему напрямую.

Флаги захвата из командной строки (числовые значения указываются после `=`):

| Назначение | Флаги |
| --- | --- |
| Управление записью | `-PerformanceInspectorAutoCapture`, `-PerformanceInspectorCaptureDuration=` |
| Средние пороги | `-PerformanceInspectorMinAverageFPS=`, `-PerformanceInspectorMaxAverageFrameTimeMs=`, `-PerformanceInspectorMaxAverageGameThreadTimeMs=`, `-PerformanceInspectorMaxAverageRenderThreadTimeMs=`, `-PerformanceInspectorMaxAverageInputLatencyTimeMs=`, `-PerformanceInspectorMaxAverageRHITTimeMs=` |
| Пиковые пороги | `-PerformanceInspectorMaxPeakFrameTimeMs=`, `-PerformanceInspectorMaxPeakGameThreadTimeMs=`, `-PerformanceInspectorMaxPeakRenderThreadTimeMs=`, `-PerformanceInspectorMaxPeakInputLatencyTimeMs=`, `-PerformanceInspectorMaxPeakRHITTimeMs=` |
| Завершение | `-PerformanceInspectorExitOnComplete`, `-PerformanceInspectorFailOnThresholdFailure` |

### UNotepad

Расширения исходников по умолчанию: `h`, `hh`, `hpp`, `hxx`, `inl`, `ipp`, `cpp`, `cc`, `cxx`, `cs`, `verse`. Редактор поддерживает строковые комментарии, дублирование и перемещение строк, очистку пробелов, преобразование табуляции и пробелов, нормализацию LF/CRLF, завершающую новую строку и переход между заголовком и исходником. Подсветка Verse только лексическая; семантическая диагностика, автодополнение и компиляция не интегрированы. Собирайте Verse в UEFN.

### ValidatorX

| Категория | Идентификаторы валидаторов |
| --- | --- |
| Blueprint | `BranchConditionValidator`, `EmptyBranchValidator`, `DeadBranchValidator`, `DebugCallValidator`, `DefaultAssignmentValidator`, `EmptyFunctionValidator`, `EmptyMacroValidator`, `UnusedFunctionValidator`, `UnusedMacroValidator`, `UnusedNodeValidator`, `GlobalVariableNeverUsedValidator`, `LocalVariableNeverUsedValidator`, `LocalGlobalNameConflictValidator`, `CircularDependencyValidator`, `LongFunctionValidator`, `TickUsageValidator`, `UnhandledCastFailureValidator`, `UnboundEventDispatcherValidator` |
| Material | `MaterialPositionOffsetValidator`, `TextureSampleCountMaterialValidator`, `TranslucentMaterialValidator`, `TwoSidedMaterialValidator` |

Замечания валидаторов требуют проверки; состояние включения сохраняется в конфигурации. Замечания по отдельным узлам могут содержать ссылки на расположение в графе Blueprint.

## Тестирование

| Плагин | Модуль Automation |
| --- | --- |
| CppTemplateGenerator | `CppTemplateGeneratorTests` |
| ContentBrowserToolkit | `ContentBrowserToolkitTests` |
| DataAssetManager | `DataAssetManagerTests` |
| OutlinerToolkit | `OutlinerToolkitTests` |
| PerformanceInspector | `PerformanceInspectorRuntime` (`WITH_DEV_AUTOMATION_TESTS`) |
| TextureChannelPacker | `TextureChannelPackerTests` |
| UNotepad | `UNotepadTests` |
| ValidatorX | `ValidatorXTests` |
| WireBundle | `WireBundleTests` |
| IntelligentViewport | `IntelligentViewportTests` (экспериментальный, отдельная проверка) |

Из корня репозитория в соответствующей ветке:

```powershell
./DevOps/Tests/Test-Project.ps1 -EngineRoot 'C:\Program Files\Epic Games\UE_5.8' -CompilerVersion '14.50.35717'
```

Для UE 5.5 выберите её установку и опустите аргумент компилятора, специфичный для 5.8. Если не заданы `-EngineRoot` и `UE_ROOT`, runner выбирает установленный движок из EngineAssociation проекта. См. [руководство DevOps](../DevOps/README.ru.md).

В сохранённых прогонах [CI UE 5.5](https://github.com/HexForgeDeveloper/Tools-Project/actions/runs/52932927347) и [CI UE 5.8](https://github.com/HexForgeDeveloper/Tools-Project/actions/runs/52933362059) успешно прошли по 266 headless-тестов для проверенных ревизий. Headless CI исключает `.UI` и WireBundle Material. При необходимости запускайте отдельные [тесты TextureChannelPacker с рендерингом](../Plugins/TextureChannelPacker/Tests/README.ru.md) и [набор WireBundle UI с рендерингом](../Plugins/WireBundle/README.ru.md#набор-ui-тестов-automation-driver). Успешная headless-проверка не подтверждает полное покрытие UI или готовность упакованного плагина.

Для локального анализа C++ см. [статический анализ с clang-tidy](StaticAnalysis.ru.md).

## Распространение и синхронизация

```text
Tools-Project/5.5 -> Tools-Plugins/5.5 -> standalone repositories/5.5
Tools-Project/5.8 -> Tools-Plugins/5.8 -> standalone repositories/5.8
```

Upstream CI и CD — отдельные ручные workflows из `main`. CI собирает и тестирует выбранную версионную ветку на Windows self-hosted runner; CD на GitHub-hosted Ubuntu проверяет успешные отчёты для актуального SHA ветки и формирует dry-run diff. Для публикации требуется явное `publish=true`; непустая публикация может запустить downstream-синхронизацию. При отсутствии изменений (no-op) коммит не создаётся.

[Tools-Plugins](https://github.com/HexForgeDeveloper/Tools-Plugins) содержит девять управляемых плагинов. Отдельные репозитории: [CppTemplateGenerator](https://github.com/HexForgeDeveloper/CppTemplateGenerator), [TextureChannelPacker](https://github.com/HexForgeDeveloper/TextureChannelPacker) и [DataAssetManager](https://github.com/HexForgeDeveloper/DataAssetManager). IntelligentViewport не экспортируется. Синхронизация обновляет исходники, а не упакованные релизы; README standalone-репозиториев поддерживаются независимо.

См. [настройку и команды CI/CD](../DevOps/README.ru.md#cicd-workflows).

## Состояние проекта и вклад

ToolsProject активно развивается; API, UI и правила валидации могут меняться. DataAssetManager имеет статус beta в исходной рабочей области, IntelligentViewport — экспериментальный. Делайте изменения целенаправленными и запускайте соответствующие тесты. См. [лицензию MIT](../LICENSE).
