<p align="center">
  <img src="Docs/Images/ToolsProjectImage.jpg" alt="Плагины ToolsProject в Unreal Editor" width="1000">
</p>

<h1 align="center">ToolsProject</h1>

<p align="center"><a href="README.md">English</a> | <strong>Русский</strong></p>

<p align="center">
  <strong>Набор редакторских инструментов Unreal Engine для более быстрых и удобных рабочих процессов.</strong>
</p>

<p align="center">
  Девять основных плагинов и один экспериментальный: управление контентом, повышение продуктивности редактора, валидация, анализ производительности и организация графов.
</p>

<p align="center">
  <img src="https://img.shields.io/badge/Unreal%20Engine-5.5%20%7C%205.8-303846" alt="Ветки Unreal Engine 5.5 и 5.8">
  <img src="https://img.shields.io/badge/Platform-Windows-0078D4" alt="Windows">
  <img src="https://img.shields.io/badge/Plugins-10-6D5BD0" alt="Десять плагинов, включая экспериментальный">
  <a href="LICENSE"><img src="https://img.shields.io/badge/License-MIT-2E9E5B" alt="Лицензия MIT"></a>
</p>

<p align="center">
  <a href="#быстрый-старт">Быстрый старт</a> •
  <a href="#один-проект-десять-инструментов">Инструменты</a> •
  <a href="Docs/Plugins.md">Документация (EN)</a> •
  <a href="#тестирование">Тестирование</a>
</p>

---

## Один проект, десять инструментов

ToolsProject объединяет инструменты для повседневных задач в Unreal Editor в одной рабочей среде. Используйте весь проект или добавляйте отдельные плагины в собственный рабочий процесс.

| Инструмент | Назначение | Возможности |
| --- | --- | --- |
| [**CppTemplateGenerator**](Plugins/CppTemplateGenerator/README.ru.md) | Работа с C++ | Создание нативных подклассов от настроенных базовых классов или обычных классов C++ через шаблон None. |
| [**ContentBrowserToolkit**](Plugins/ContentBrowserToolkit/README.ru.md) | Аудит контента | Поиск использования ассетов в картах, предварительный просмотр миграции папок и сравнение настроек ассетов прямо в Content Browser. |
| [**DataAssetManager**](Plugins/DataAssetManager/README.ru.md) | Data Assets | Просмотр, фильтрация, валидация, сравнение и массовое обслуживание Data Assets. |
| [**OutlinerToolkit**](Plugins/OutlinerToolkit/README.ru.md) | Организация сцены | Дополнительные столбцы Outliner, пакетные операции с акторами, фильтры и аудит мира. |
| [**PerformanceInspector**](Plugins/PerformanceInspector/PerformanceInspector/README.ru.md) | Производительность | Сбор метрик кадров, просмотр графиков в реальном времени, маркеры и экспорт отчётов. |
| [**TextureChannelPacker**](Plugins/TextureChannelPacker/README.ru.md) | Текстуры | Упаковка, переупаковка, распаковка и предварительный просмотр каналов текстур с использованием пресетов. |
| [**UNotepad**](Plugins/UNotepad/README.ru.md) | Редактирование | Редактирование текста, исходного кода, JSON, CSV и Verse без выхода из Unreal Editor. |
| [**ValidatorX**](Plugins/ValidatorX/README.ru.md) | Валидация | Управление валидаторами проекта через панель Data Validation с поиском. |
| [**WireBundle**](Plugins/WireBundle/README.ru.md) | Графы | Организация связей Blueprint и Material с использованием нативных узлов перенаправления (reroute). |
| [**IntelligentViewport — Experimental**](Plugins/IntelligentViewport/README.ru.md) | Поиск во вьюпорте | Поиск загруженных акторов по имени, тегу, имени компонента или материалу; просмотр совпадений, выделение и фокусировка. |

<p align="center">
  <a href="Docs/Plugins.md"><strong>Полное руководство по плагинам (EN)</strong></a>
</p>

**Экспериментальный плагин:** Intelligent Viewport доступен в ветках main и 5.8. Его API и поведение могут меняться; он не входит в текущую цепочку экспорта девяти основных плагинов.

## Подробнее об инструментах

<table>
  <tr>
    <td width="50%">
      <a href="Plugins/DataAssetManager/README.ru.md"><img src="Plugins/DataAssetManager/Resources/DataAssetManagerImage.jpg" alt="Data Asset Manager"></a>
    </td>
    <td width="50%">
      <a href="Plugins/OutlinerToolkit/README.ru.md"><img src="Plugins/OutlinerToolkit/Resources/OutlinerToolkitImage.jpg" alt="Outliner Toolkit"></a>
    </td>
  </tr>
  <tr>
    <td width="50%">
      <a href="Plugins/PerformanceInspector/PerformanceInspector/README.ru.md"><img src="Plugins/PerformanceInspector/PerformanceInspector/Resources/PIImage.jpg" alt="Performance Inspector"></a>
    </td>
    <td width="50%">
      <a href="Plugins/TextureChannelPacker/README.ru.md"><img src="Plugins/TextureChannelPacker/Resources/TextureChannelPackerImage.jpg" alt="Texture Channel Packer"></a>
    </td>
  </tr>
</table>

## Быстрый старт

### Выберите ветку движка

| Ветка | Движок | Проверка |
| --- | --- | --- |
| [`5.5`](https://github.com/HexForgeDeveloper/Tools-Project/tree/5.5) | UE 5.5 | [266 headless-тестов пройдены](https://github.com/HexForgeDeveloper/Tools-Project/actions/runs/52932927347) на коммите `73238d8`. |
| [`main`](https://github.com/HexForgeDeveloper/Tools-Project/tree/main) | UE 5.8 | Основная ветка разработки; ручной CI проверяет выбранную версионную ветку. |
| [`5.8`](https://github.com/HexForgeDeveloper/Tools-Project/tree/5.8) | UE 5.8 | [266 headless-тестов пройдены](https://github.com/HexForgeDeveloper/Tools-Project/actions/runs/52933362059) на коммите `8c3efe5`. |

Используйте Windows x64, соответствующую версию Unreal Engine, совместимый инструментарий Visual Studio C++ и Windows SDK. В проверенной конфигурации CI для UE 5.8 явно задан MSVC `14.50.35717`. Подробности в [руководстве DevOps](DevOps/README.ru.md).

### Откройте проект

```powershell
git clone --branch main https://github.com/HexForgeDeveloper/Tools-Project.git
cd Tools-Project
```

Для экспортной ветки UE 5.8 используйте `--branch 5.8`, для UE 5.5 — `--branch 5.5`. Закройте редактор перед переключением веток движка. Перегенерируйте файлы проекта и пересоберите его соответствующей версией движка. После переключения может потребоваться очистка ранее сгенерированных бинарных файлов и файлов проекта.

1. Сгенерируйте файлы Visual Studio для `ToolsProject.uproject` соответствующей версией движка.
2. Соберите `ToolsProjectEditor` в конфигурации **Win64 / Development Editor**.
3. Откройте `ToolsProject.uproject` тем же движком и запускайте инструменты из меню или панели редактора.

Каждый плагин имеет собственный README, ссылки приведены в таблице выше.
Устанавливаемый каталог Performance Inspector вложен в `Plugins/PerformanceInspector/PerformanceInspector`.
Полное описание функций доступно в [руководстве по плагинам (EN)](Docs/Plugins.md).

### Использование отдельных плагинов

Плагины синхронизируются с [Tools-Plugins](https://github.com/HexForgeDeveloper/Tools-Plugins). Выберите ветку `5.5` или `5.8`, соответствующую версии вашего движка, скопируйте нужную папку плагина в каталог `Plugins` своего проекта, перегенерируйте файлы проекта и соберите Editor target. CppTemplateGenerator, TextureChannelPacker и DataAssetManager также имеют отдельные репозитории, указанные в [руководстве по плагинам (EN)](Docs/Plugins.md#distribution-and-synchronization).

## Тестирование

Общепроектный скрипт собирает редактор и проверяет выбранные headless-тесты девяти групп плагинов. Запускайте из корня репозитория с явным указанием движка:

```powershell
./DevOps/Tests/Test-Project.ps1 -EngineRoot 'C:\Program Files\Epic Games\UE_5.8' -CompilerVersion '14.50.35717'
```

Для ветки `5.5` укажите установку UE 5.5 в `-EngineRoot` и опустите аргумент компилятора, специфичный для 5.8. Без `-EngineRoot` или `UE_ROOT` скрипт выбирает установленный движок из EngineAssociation проекта.

Отчёты сохраняются в уникальном каталоге внутри `Saved/CI`. CI исключает тесты `.UI` и сценарии WireBundle Material. Проверенные [прогон UE 5.5](https://github.com/HexForgeDeveloper/Tools-Project/actions/runs/52932927347) и [прогон UE 5.8](https://github.com/HexForgeDeveloper/Tools-Project/actions/runs/52933362059) завершились с 266 пройденными headless-тестами каждый. Это подтверждает конкретные протестированные ревизии, но не полное покрытие UI или готовность пакетов плагинов к установке.

Для тестов TextureChannelPacker с рендерингом см. [инструкции тестирования](Plugins/TextureChannelPacker/Tests/README.ru.md).
Для сценариев WireBundle с рендерингом см. [README](Plugins/WireBundle/README.ru.md).

### GitHub Actions

CI и CD — отдельные ручные workflows из ветки `main`. В GitHub Actions выберите **CI - Tools Project**, ветку workflow main и версию движка, затем запустите проверку на выделенном Windows self-hosted runner. После успешного CI для актуального SHA версионной ветки запустите **CD - Sync Plugins** на GitHub-hosted Ubuntu. По умолчанию CD выполняет dry-run; включайте **publish** только после анализа diff. Репозиторий с набором плагинов экспортирует изменённые CppTemplateGenerator, TextureChannelPacker и DataAssetManager в соответствующие standalone-ветки.

Подробный порядок работы описан в [руководстве CI/CD](DevOps/README.ru.md).

Для локального статического анализа C++ выполните `./DevOps/Analysis/Analyze-Code.ps1 -EngineRoot 'C:\Program Files\Epic Games\UE_5.8' -Plugin ContentBrowserToolkit`.
См. [руководство по настройке clang-tidy и отчётам (EN)](Docs/StaticAnalysis.md) с требованиями LLVM, выбором файлов и кодами завершения диагностики.

## Состояние проекта

ToolsProject активно развивается. Инструменты редактора готовы к использованию, однако API, детали интерфейса и правила валидации могут изменяться.

Вклад в проект приветствуется. Делайте изменения целенаправленными и запускайте соответствующие автоматизированные тесты изменённых плагинов.

## Лицензия

Проект распространяется по [лицензии MIT](LICENSE).
