// Localised strings for the in-game settings panel.
//
// The panel language follows the subtitle library locale (config.ini `locale`)
// unless `menu_language` selects one explicitly. Row order of every
// NSR_UI_STRINGS entry is:
//   zh-Hans, zh-Hant, en, ja, ko, ru, es, pt, fr, de, it, pl
#pragma once

#include <string>
#include <string_view>

namespace nsr {

enum UiLanguage : int {
    kLangZhHans = 0,
    kLangZhHant = 1,
    kLangEn = 2,
    kLangJa = 3,
    kLangKo = 4,
    kLangRu = 5,
    kLangEs = 6,
    kLangPt = 7,
    kLangFr = 8,
    kLangDe = 9,
    kLangIt = 10,
    kLangPl = 11,
    kLangCount = 12
};

constexpr int kMenuLanguageAuto = -1;

// X-macro table: name followed by one string per language (12 columns).
#define NSR_UI_STRINGS(X)                                                                          \
    X(Title, "GtaNativeSub 设置", "GtaNativeSub 設定", "GtaNativeSub Settings",                    \
      "GtaNativeSub 設定", "GtaNativeSub 설정", "GtaNativeSub Настройки",                          \
      "GtaNativeSub Ajustes", "GtaNativeSub Configurações", "GtaNativeSub Paramètres",             \
      "GtaNativeSub Einstellungen", "GtaNativeSub Impostazioni", "GtaNativeSub Ustawienia")        \
    X(SectionSubtitle, "字幕替换", "字幕替換", "Subtitle replacement", "字幕の置き換え",           \
      "자막 교체", "Замена субтитров", "Reemplazo de subtítulos", "Substituição de legendas",      \
      "Remplacement des sous-titres", "Untertitel ersetzen", "Sostituzione sottotitoli",           \
      "Zamiana napisów")                                                                           \
    X(SectionMatching, "匹配参数", "比對參數", "Matching", "マッチング", "일치 설정",              \
      "Сопоставление", "Coincidencia", "Correspondência", "Correspondance", "Abgleich",            \
      "Corrispondenza", "Dopasowywanie")                                                           \
    X(SectionAudio, "音频字幕", "音訊字幕", "Audio captions", "音声キャプション", "오디오 자막",   \
      "Аудиосубтитры", "Subtítulos de audio", "Legendas de áudio", "Sous-titres audio",            \
      "Audio-Untertitel", "Sottotitoli audio", "Napisy audio")                                     \
    X(SectionPlacement, "位置范围", "位置範圍", "Placement ranges", "表示位置の範囲",              \
      "배치 범위", "Области размещения", "Rangos de posición", "Faixas de posição",                \
      "Plages de placement", "Platzierungsbereiche", "Intervalli di posizione", "Zakresy położenia") \
    X(SectionCategories, "分类显示与样式", "分類顯示與樣式", "Caption categories",                 \
      "カテゴリ表示とスタイル", "카테고리 표시 및 스타일", "Категории субтитров",                 \
      "Categorías de subtítulos", "Categorias de legendas", "Catégories de sous-titres",           \
      "Untertitelkategorien", "Categorie sottotitoli", "Kategorie napisów")                        \
    X(SectionMaintenance, "维护", "維護", "Maintenance", "メンテナンス", "유지 관리",              \
      "Обслуживание", "Mantenimiento", "Manutenção", "Maintenance", "Wartung", "Manutenzione",     \
      "Konserwacja")                                                                               \
    X(Enabled, "启用字幕替换", "啟用字幕替換", "Enabled", "字幕置換を有効化", "자막 교체 사용",    \
      "Включить замену", "Activado", "Ativado", "Activé", "Aktiviert", "Attivo", "Włączone")       \
    X(Fuzzy, "模糊匹配", "模糊比對", "Fuzzy match", "あいまい一致", "유사 일치",                   \
      "Нечёткое совпадение", "Coincidencia difusa", "Correspondência aproximada",                 \
      "Correspondance approximative", "Unscharfer Abgleich", "Corrispondenza approssimativa",      \
      "Dopasowanie przybliżone")                                                                   \
    X(Threshold, "模糊阈值", "模糊門檻", "Threshold", "しきい値", "유사도 임계값", "Порог",         \
      "Umbral", "Limite", "Seuil", "Schwellenwert", "Soglia", "Próg")                              \
    X(Margin, "模糊容差", "模糊容差", "Margin", "マージン", "여유값", "Запас", "Margen", "Margem", \
      "Marge", "Abstand", "Margine", "Margines")                                                   \
    X(AnyCaller, "允许任意调用方", "允許任意呼叫端", "Any caller", "任意の呼び出し元を許可",       \
      "모든 호출자 허용", "Любой вызывающий", "Cualquier llamador", "Qualquer chamador",           \
      "Tout appelant", "Beliebiger Aufrufer", "Qualsiasi chiamante", "Dowolny wywołujący")        \
    X(LogMatches, "匹配日志", "比對日誌", "Log matches", "一致をログ出力", "일치 로그 기록",       \
      "Журнал совпадений", "Registrar coincidencias", "Registrar correspondências",               \
      "Journaliser les correspondances", "Treffer protokollieren", "Registra corrispondenze",      \
      "Zapisuj dopasowania")                                                                       \
    X(CaptionRender, "字幕显示方式", "字幕顯示方式", "Caption render", "字幕の表示方式",           \
      "자막 표시 방식", "Способ показа", "Modo de visualización", "Modo de exibição",              \
      "Mode d'affichage", "Anzeigemodus", "Modalità di visualizzazione", "Sposób wyświetlania")   \
    X(MenuLanguage, "显示语言", "顯示語言", "Display language", "表示言語", "표시 언어",           \
      "Язык интерфейса", "Idioma de visualización", "Idioma de exibição",                          \
      "Langue d'affichage", "Anzeigesprache", "Lingua di visualizzazione",                         \
      "Język wyświetlania")                                                                        \
    X(TranslationLanguage, "翻译语言", "翻譯語言", "Translation language", "翻訳言語",             \
      "번역 언어", "Язык перевода", "Idioma de traducción", "Idioma da tradução",                  \
      "Langue de traduction", "Übersetzungssprache", "Lingua di traduzione",                       \
      "Język tłumaczenia")                                                                         \
    X(MenuHotkey, "菜单快捷键", "選單快捷鍵", "Menu hotkey", "メニューのホットキー", "메뉴 단축키", \
      "Клавиша меню", "Tecla del menú", "Tecla de atalho do menu", "Raccourci du menu",            \
      "Menü-Taste", "Tasto del menu", "Klawisz menu")                                              \
    X(HotkeyPrompt, "按新键…", "按新鍵…", "Press key…", "キーを押す…", "키 누르기…", "Клавиша…",   \
      "Pulse tecla…", "Pressione…", "Touche…", "Taste…", "Premi tasto…", "Klawisz…")               \
    X(SectionPanel, "面板与语言", "面板與語言", "Panel & language", "パネルと言語", "패널 및 언어", \
      "Панель и язык", "Panel e idioma", "Painel e idioma", "Panneau et langue",                   \
      "Panel & Sprache", "Pannello e lingua", "Panel i język")                                     \
    X(TopY, "顶部位置", "頂部位置", "Top position", "上部の位置", "상단 위치", "Позиция сверху",   \
      "Posición superior", "Posição superior", "Position haute", "Obere Position",                 \
      "Posizione superiore", "Pozycja górna")                                                      \
    X(BottomY, "底部位置", "底部位置", "Bottom position", "下部の位置", "하단 위치",               \
      "Позиция снизу", "Posición inferior", "Posição inferior", "Position basse",                  \
      "Untere Position", "Posizione inferiore", "Pozycja dolna")                                   \
    X(SideY, "侧面垂直位置", "側面垂直位置", "Side vertical position", "左右の垂直位置",           \
      "측면 세로 위치", "Боковая позиция по вертикали", "Posición vertical lateral",               \
      "Posição vertical lateral", "Position verticale latérale", "Seitliche Vertikalposition",     \
      "Posizione verticale laterale", "Boczna pozycja pionowa")                                    \
    X(SideWidth, "侧面最大宽度", "側面最大寬度", "Side max width", "左右の最大幅",                 \
      "측면 최대 너비", "Ширина боковой колонки", "Ancho lateral máximo", "Largura lateral máxima", \
      "Largeur latérale max.", "Maximale Seitenbreite", "Larghezza laterale max",                  \
      "Maks. szerokość boczna")                                                                    \
    X(SideInset, "侧面边距", "側面邊距", "Side edge inset", "左右の余白", "측면 여백",               \
      "Боковой отступ", "Margen lateral", "Margem lateral", "Marge latérale", "Seitenrand",        \
      "Margine laterale", "Margines boczny")                                                       \
    X(Reload, "重新加载词库", "重新載入詞庫", "Reload map", "辞書を再読み込み",                     \
      "번역 사전 다시 불러오기", "Перезагрузить словарь", "Recargar diccionario",                  \
      "Recarregar dicionário", "Recharger le dictionnaire", "Wörterbuch neu laden",               \
      "Ricarica dizionario", "Przeładuj słownik")                                                  \
    X(Reset, "恢复默认设置", "恢復預設設定", "Restore defaults", "既定値に戻す", "기본값 복원",     \
      "Сбросить настройки", "Restaurar valores", "Restaurar padrões",                              \
      "Rétablir les valeurs par défaut", "Standard wiederherstellen", "Ripristina predefiniti",    \
      "Przywróć domyślne")                                                                         \
    X(Close, "关闭面板", "關閉面板", "Close", "パネルを閉じる", "패널 닫기", "Закрыть", "Cerrar",   \
      "Fechar", "Fermer", "Schließen", "Chiudi", "Zamknij")                                        \
    X(Back, "返回分类列表", "返回分類列表", "Back to categories", "カテゴリ一覧に戻る",            \
      "카테고리 목록으로", "Назад к категориям", "Volver a categorías", "Voltar às categorias",    \
      "Retour aux catégories", "Zurück zu den Kategorien", "Torna alle categorie",                 \
      "Wróć do kategorii")                                                                         \
    X(On, "开", "開", "ON", "オン", "켜짐", "ВКЛ", "SÍ", "SIM", "OUI", "EIN", "SÌ", "WŁ.")         \
    X(Off, "关", "關", "OFF", "オフ", "꺼짐", "ВЫКЛ", "NO", "NÃO", "NON", "AUS", "NO", "WYŁ.")     \
    X(RenderNative, "原生队列", "原生佇列", "Native queue", "ネイティブキュー", "네이티브 대기열", \
      "Очередь игры", "Cola nativa", "Fila nativa", "File native", "Native Warteschlange",         \
      "Coda nativa", "Kolejka natywna")                                                            \
    X(RenderOverlay, "自定义叠加", "自訂疊加", "Custom overlay", "カスタムオーバーレイ",            \
      "사용자 오버레이", "Свой оверлей", "Superposición propia", "Sobreposição própria",           \
      "Superposition personnalisée", "Eigene Überlagerung", "Overlay personalizzato",              \
      "Własna nakładka")                                                                           \
    X(PosBottom, "底部原生", "底部原生", "Bottom (native)", "下部（ネイティブ）", "하단(기본)",     \
      "Снизу (как в игре)", "Abajo (nativo)", "Inferior (nativo)", "Bas (natif)",                  \
      "Unten (nativ)", "In basso (nativo)", "Dół (natywnie)")                                      \
    X(PosTop, "顶部", "頂部", "Top", "上部", "상단", "Сверху", "Arriba", "Superior", "Haut", "Oben", \
      "In alto", "Góra")                                                                           \
    X(PosLeft, "左侧", "左側", "Left", "左側", "왼쪽", "Слева", "Izquierda", "Esquerda", "Gauche", \
      "Links", "Sinistra", "Lewo")                                                                 \
    X(PosRight, "右侧", "右側", "Right", "右側", "오른쪽", "Справа", "Derecha", "Direita", "Droite", \
      "Rechts", "Destra", "Prawo")                                                                 \
    X(FooterMain, "↑↓ 选择  ←→ 调整  Enter 进入/开关  Tab 切页  Esc 关闭",                          \
      "↑↓ 選擇  ←→ 調整  Enter 進入/開關  Tab 切換頁面  Esc 關閉",                                  \
      "↑↓ Select  ←→ Adjust  Enter Open/Toggle  Tab Page  Esc Close",                               \
      "↑↓ 選択  ←→ 調整  Enter 開く/切替  Tab ページ  Esc 閉じる",                                  \
      "↑↓ 선택  ←→ 조정  Enter 열기/전환  Tab 페이지  Esc 닫기",                                    \
      "↑↓ Выбор  ←→ Изменить  Enter Открыть/Переключить  Tab Страница  Esc Закрыть",                \
      "↑↓ Elegir  ←→ Ajustar  Enter Abrir/Cambiar  Tab Página  Esc Cerrar",                         \
      "↑↓ Escolher  ←→ Ajustar  Enter Abrir/Alternar  Tab Página  Esc Fechar",                      \
      "↑↓ Choisir  ←→ Ajuster  Enter Ouvrir/Basculer  Tab Page  Esc Fermer",                        \
      "↑↓ Wählen  ←→ Ändern  Enter Öffnen/Umschalten  Tab Seite  Esc Schließen",                    \
      "↑↓ Seleziona  ←→ Regola  Enter Apri/Attiva  Tab Pagina  Esc Chiudi",                         \
      "↑↓ Wybór  ←→ Zmiana  Enter Otwórz/Przełącz  Tab Strona  Esc Zamknij")                        \
    X(FooterDetail, "↑↓ 选择    ←→ 调整数值/颜色    Enter 开关/返回    Esc 返回",                   \
      "↑↓ 選擇    ←→ 調整數值/顏色    Enter 開關/返回    Esc 返回",                                  \
      "↑↓ Select    ←→ Adjust value/colour    Enter Toggle/Back    Esc Back",                      \
      "↑↓ 選択    ←→ 値/色を調整    Enter 切替/戻る    Esc 戻る",                                    \
      "↑↓ 선택    ←→ 값/색상 조정    Enter 전환/뒤로    Esc 뒤로",                                  \
      "↑↓ Выбор    ←→ Значение/цвет    Enter Переключить/Назад    Esc Назад",                     \
      "↑↓ Elegir    ←→ Ajustar valor/color    Enter Cambiar/Atrás    Esc Atrás",                   \
      "↑↓ Escolher    ←→ Ajustar valor/cor    Enter Alternar/Voltar    Esc Voltar",                \
      "↑↓ Choisir    ←→ Régler valeur/couleur    Enter Basculer/Retour    Esc Retour",             \
      "↑↓ Auswählen    ←→ Wert/Farbe ändern    Enter Umschalten/Zurück    Esc Zurück",             \
      "↑↓ Seleziona    ←→ Regola valore/colore    Enter Attiva/Indietro    Esc Indietro",          \
      "↑↓ Wybór    ←→ Zmień wartość/kolor    Enter Przełącz/Wróć    Esc Wróć")                      \
    X(DetailShow, "显示该分类", "顯示此分類", "Show this category", "このカテゴリを表示",            \
      "이 카테고리 표시", "Показывать категорию", "Mostrar esta categoría", "Mostrar esta categoria", \
      "Afficher cette catégorie", "Kategorie anzeigen", "Mostra questa categoria",                 \
      "Pokaż kategorię")                                                                           \
    X(DetailPosition, "显示位置", "顯示位置", "Position", "表示位置", "표시 위치", "Позиция",       \
      "Posición", "Posição", "Position", "Position", "Posizione", "Pozycja")                       \
    X(DetailScale, "字号大小", "字號大小", "Font size", "文字サイズ", "글자 크기",                  \
      "Размер шрифта", "Tamaño de letra", "Tamanho da fonte", "Taille de police", "Schriftgröße",  \
      "Dimensione testo", "Rozmiar czcionki")                                                      \
    X(DetailSpeakerColor, "说话人颜色", "說話人顏色", "Speaker color", "話者名の色", "화자 색상",    \
      "Цвет говорящего", "Color del hablante", "Cor do locutor", "Couleur du locuteur",            \
      "Sprecherfarbe", "Colore parlante", "Kolor mówiącego")                                       \
    X(DetailTextColor, "正文颜色", "正文顏色", "Text color", "本文の色", "본문 색상",               \
      "Цвет текста", "Color del texto", "Cor do texto", "Couleur du texte", "Textfarbe",           \
      "Colore testo", "Kolor tekstu")                                                              \
    X(DetailOutlineColor, "描边颜色", "描邊顏色", "Outline color", "縁取りの色", "외곽선 색상",     \
      "Цвет обводки", "Color del contorno", "Cor do contorno", "Couleur du contour", "Konturfarbe", \
      "Colore contorno", "Kolor obrysu")                                                           \
    X(CategoryRadio, "广播和播客", "廣播與播客", "Radio & podcasts", "ラジオとポッドキャスト",      \
      "라디오 및 팟캐스트", "Радио и подкасты", "Radio y pódcast", "Rádio e podcasts",             \
      "Radio et podcasts", "Radio & Podcasts", "Radio e podcast", "Radio i podcasty")              \
    X(CategoryMusic, "音乐和歌词", "音樂與歌詞", "Music & lyrics", "音楽と歌詞", "음악 및 가사",    \
      "Музыка и тексты", "Música y letras", "Música e letras", "Musique et paroles",               \
      "Musik & Liedtexte", "Musica e testi", "Muzyka i teksty")                                    \
    X(CategoryNpc, "NPC对话", "NPC對話", "NPC dialogue", "NPC の会話", "NPC 대화",                 \
      "Диалоги NPC", "Diálogos de NPC", "Diálogos de NPC", "Dialogues des PNJ", "NPC-Dialoge",     \
      "Dialoghi NPC", "Dialogi NPC")                                                               \
    X(CategoryPolice, "警用无线电", "警用無線電", "Police radio", "警察無線", "경찰 무선",          \
      "Полицейская рация", "Radio policial", "Rádio policial", "Radio de police", "Polizeifunk",   \
      "Radio di polizia", "Radio policyjne")                                                       \
    X(CategoryMilitary, "零英里：基地和军用无线电", "零英里：基地與軍用無線電",                    \
      "Mile Zero: base & military radio", "マイルゼロ：基地と軍用無線", "마일 제로: 기지 및 군용 무선", \
      "Майл-Зиро: база и военная рация", "Mile Zero: base y radio militar",                       \
      "Mile Zero: base e rádio militar", "Mile Zero : base et radio militaire",                   \
      "Mile Zero: Basis- & Militärfunk", "Mile Zero: base e radio militare",                      \
      "Mile Zero: baza i radio wojskowe")                                                          \
    X(CategoryPoliceReport, "警务报道补充", "警務報導補充", "Police report extras",                \
      "警察レポート補足", "경찰 보고 보충", "Дополнения к полицейским сводкам",                   \
      "Extras de informes policiales", "Extras de relatórios policiais",                           \
      "Compléments des rapports de police", "Ergänzungen zu Polizeiberichten",                    \
      "Extra dei rapporti di polizia", "Uzupełnienia raportów policji")                            \
    X(TabGeneral, "通用", "通用", "General", "一般", "일반", "Общие", "General", "Geral", "Général", \
      "Allgemein", "Generale", "Ogólne")                                                           \
    X(TabCategories, "分类", "分類", "Categories", "カテゴリ", "카테고리", "Категории",           \
      "Categorías", "Categorias", "Catégories", "Kategorien", "Categorie", "Kategorie")            \
    X(TabPlacement, "位置", "位置", "Placement", "位置", "배치", "Размещение", "Posición",         \
      "Posição", "Placement", "Platzierung", "Posizione", "Położenie")                             \
    X(TabPanel, "面板", "面板", "Panel", "パネル", "패널", "Панель", "Panel", "Painel", "Panneau",  \
      "Panel", "Pannello", "Panel")                                                                \
    X(TabUpdate, "更新", "更新", "Updates", "更新", "업데이트", "Обновления", "Actualizaciones", "Atualizações", "Mises à jour", "Aktualisierung", "Aggiornamenti", "Aktualizacje")\
    X(SectionUpdate, "检查更新", "檢查更新", "Update check", "更新チェック", "업데이트 확인", "Проверка обновлений", "Comprobación de actualizaciones", "Verificação de atualizações", "Vérification des mises à jour", "Aktualitätsprüfung", "Controllo aggiornamenti", "Sprawdzanie aktualizacji")\
    X(CheckUpdates, "立即检查更新", "立即檢查更新", "Check for updates", "更新を確認", "업데이트 확인", "Проверить обновления", "Buscar actualizaciones", "Verificar atualizações", "Vérifier les mises à jour", "Nach Updates suchen", "Controlla aggiornamenti", "Sprawdź aktualizacje")\
    X(UpdateMod, "更新本 Mod", "更新本 Mod", "Update this mod", "Mod を更新", "이 Mod 업데이트", "Обновить мод", "Actualizar el mod", "Atualizar o mod", "Mettre à jour le mod", "Mod aktualisieren", "Aggiorna il mod", "Zaktualizuj mod")\
    X(UpdateTranslation, "更新翻译库", "更新翻譯庫", "Update translation data", "翻訳データを更新", "번역 데이터 업데이트", "Обновить переводы", "Actualizar traducciones", "Atualizar traduções", "Mettre à jour les traductions", "Übersetzungen aktualisieren", "Aggiorna traduzioni", "Zaktualizuj tłumaczenia")\
    X(UpdateInfo, "更新状态", "更新狀態", "Status", "状態", "상태", "Состояние", "Estado", "Estado", "État", "Status", "Stato", "Stan")\
    X(UpdateChecking, "正在检查…", "正在檢查…", "Checking…", "確認中…", "확인 중…", "Проверка…", "Comprobando…", "Verificando…", "Vérification…", "Prüfung…", "Verifica…", "Sprawdzanie…")\
    X(UpdateDownloading, "正在下载…", "正在下載…", "Downloading…", "ダウンロード中…", "다운로드 중…", "Загрузка…", "Descargando…", "Baixando…", "Téléchargement…", "Herunterladen…", "Download…", "Pobieranie…")\
    X(UpdateUpToDate, "已是最新", "已是最新", "Up to date", "最新です", "최신 버전", "Актуально", "Al día", "Atualizado", "À jour", "Aktuell", "Aggiornato", "Aktualne")\
    X(UpdateConfirmTitle, "确认更新", "確認更新", "Confirm update", "更新の確認", "업데이트 확인", "Подтверждение обновления", "Confirmar actualización", "Confirmar atualização", "Confirmer la mise à jour", "Update bestätigen", "Conferma aggiornamento", "Potwierdź aktualizację")\
    X(UpdateConfirmYes, "是，立即下载", "是，立即下載", "Yes, download", "はい、ダウンロード", "예, 다운로드", "Да, загрузить", "Sí, descargar", "Sim, baixar", "Oui, télécharger", "Ja, herunterladen", "Sì, scarica", "Tak, pobierz")\
    X(UpdateConfirmNo, "否，取消", "否，取消", "No, cancel", "いいえ、キャンセル", "아니요, 취소", "Нет, отмена", "No, cancelar", "Não, cancelar", "Non, annuler", "Nein, abbrechen", "No, annulla", "Nie, anuluj")\
    X(UpdateReady, "已下载，退出游戏后自动安装", "已下載，退出遊戲後自動安裝", "Downloaded; installs after you quit", "ダウンロード済み・ゲーム終了後に自動インストール", "다운로드 완료, 게임 종료 후 자동 설치", "Загружено; установится после выхода", "Descargado; se instala al salir", "Baixado; instala ao sair", "Téléchargé ; installation à la sortie", "Heruntergeladen; Installation nach Beenden", "Scaricato; installazione all'uscita", "Pobrano; instalacja po wyjściu")\
    X(UpdateOffline, "无法连接更新服务器", "無法連接更新伺服器", "Cannot reach update server", "更新サーバーに接続できません", "업데이트 서버에 연결할 수 없음", "Нет связи с сервером обновлений", "No se puede conectar", "Não foi possível conectar", "Serveur inaccessible", "Update-Server nicht erreichbar", "Server non raggiungibile", "Nie można połączyć")\
    X(FooterConfirm, "Enter 确认  Esc 取消", "Enter 確認  Esc 取消", "Enter Confirm  Esc Cancel", "Enter 確定  Esc キャンセル", "Enter 확인  Esc 취소", "Enter Подтвердить  Esc Отмена", "Enter Confirmar  Esc Cancelar", "Enter Confirmar  Esc Cancelar", "Enter Confirmer  Esc Annuler", "Enter Bestätigen  Esc Abbrechen", "Enter Conferma  Esc Annulla", "Enter Potwierdź  Esc Anuluj")\
    X(FooterUpdate, "↑↓ 选择  Enter 检查/更新  Tab 切页  Esc 关闭", "↑↓ 選擇  Enter 檢查/更新  Tab 切頁  Esc 關閉", "↑↓ Select  Enter Check/Update  Tab Page  Esc Close", "↑↓ 選択  Enter 確認/更新  Tab ページ  Esc 閉じる", "↑↓ 선택  Enter 확인/업데이트  Tab 페이지  Esc 닫기", "↑↓ Выбор  Enter Проверить/Обновить  Tab Страница  Esc Закрыть", "↑↓ Seleccionar  Enter Comprobar/Actualizar  Tab Página  Esc Cerrar", "↑↓ Selecionar  Enter Verificar/Atualizar  Tab Página  Esc Fechar", "↑↓ Sélectionner  Enter Vérifier/Mettre à jour  Tab Page  Esc Fermer", "↑↓ Auswählen  Enter Prüfen/Aktualisieren  Tab Seite  Esc Schließen", "↑↓ Seleziona  Enter Controlla/Aggiorna  Tab Pagina  Esc Chiudi", "↑↓ Wybierz  Enter Sprawdź/Aktualizuj  Tab Strona  Esc Zamknij")\
    X(Auto, "自动", "自動", "Auto", "自動", "자동", "Авто", "Automático", "Automático", "Auto",    \
      "Automatisch", "Automatico", "Automatycznie")

enum UiString : int {
#define NSR_UI_ENUM(name, ...) kStr##name,
    NSR_UI_STRINGS(NSR_UI_ENUM)
#undef NSR_UI_ENUM
    kStrCount
};

// Returns the translated string for `language` (clamped/fallback English).
const char* Tr(int language, UiString id);
const char* Tr(int language, int string_id);

// Maps a subtitle library locale (BCP-47, e.g. "zh-Hans", "en-US", "ja-JP")
// to a menu language; unknown locales fall back to English.
int UiLanguageForLocale(std::string_view locale);
// Parses a config.ini `menu_language` value: "auto" (or empty) -> -1, or a
// supported language tag/name. Returns false for unsupported values.
bool ParseMenuLanguage(std::string_view text, int* language);
// "auto" for -1, otherwise the BCP-47 tag of the language.
const char* MenuLanguageKey(int language);
// Native display name ("简体中文", "English", ...); "auto" -> "Auto".
const char* MenuLanguageName(int language);
// Human-readable label of a subtitle translation library locale, e.g.
// "简体中文 (zh-Hans)" or "English (en-US)"; unknown locales are returned as-is.
std::string LibraryDisplayName(std::string_view locale);

}  // namespace nsr
