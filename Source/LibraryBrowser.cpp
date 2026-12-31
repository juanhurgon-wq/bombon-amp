#include "LibraryBrowser.h"
using namespace juce;

LibraryBrowser::LibraryBrowser(JHHurtadoProcessor& p)
    : Thread("JH Library"), proc(p), progress(progressValue)
{
    setOpaque(true);
    auto setupBtn = [this](TextButton& b) { addAndMakeVisible(b); };
    setupBtn(tabPcBtn); setupBtn(tabToneBtn); setupBtn(closeBtn);
    setupBtn(scanBtn); setupBtn(addFolderBtn); setupBtn(loadABtn);
    setupBtn(loadBBtn); setupBtn(loadNamBtn); setupBtn(toneSearchBtn);
    setupBtn(toneLoadBtn); setupBtn(toneRandomBtn);
    setupBtn(tabFavBtn); setupBtn(favSaveBtn);
    setupBtn(favLoadBtn); setupBtn(favDeleteBtn);
    addAndMakeVisible(searchBox); addAndMakeVisible(toneQuery);
    addAndMakeVisible(toneKey); addAndMakeVisible(filterBox);
    addAndMakeVisible(toneGearBox); addAndMakeVisible(statusLabel);
    addAndMakeVisible(keyLabel); addAndMakeVisible(list);
    addAndMakeVisible(progress);
    progress.setVisible(false);

    searchBox.setTextToShowWhenEmpty("Buscar por nombre...", Colours::grey);
    searchBox.onTextChange = [this] { refreshList(); };
    filterBox.addItemList({ "Todo", "Solo IR / cabinets", "Solo capturas / amplis" }, 1);
    filterBox.setSelectedId(1, dontSendNotification);
    filterBox.onChange = [this] { refreshList(); };
    list.setModel(this);
    list.setRowHeight(24);

    toneQuery.setTextToShowWhenEmpty("Ej.: plexi, 5150, mesa cab...", Colours::grey);
    toneQuery.onReturnKey = [this] { toneSearch(); };
    toneGearBox.addItemList({ "Todo", "Solo IR (cabinet)", "Solo ampli+cabina", "Solo cabezal" }, 1);
    toneGearBox.setSelectedId(1, dontSendNotification);
    keyLabel.setText("Clave secreta o token de Tone3000 (Ajustes > API Keys en tone3000.com). "
                     "Se guarda solo en tu PC:", dontSendNotification);
    keyLabel.setFont(Font(FontOptions(12.0f)));
    toneKey.setPasswordCharacter('*');
    toneKey.setTextToShowWhenEmpty("Pega aqui tu clave t3k_cs_... o token", Colours::grey);
    toneKey.onFocusLost = [this] { saveSettings(); };

    tabPcBtn.onClick = [this] { showTab(0); };
    tabToneBtn.onClick = [this] { showTab(1); };
    tabFavBtn.onClick = [this] { showTab(2); };
    favSaveBtn.onClick = [this] {
        setStatus(saveCurrentCombination(proc));
        loadFavs(); updateSavedIndicator(); refreshList();
    };
    favLoadBtn.onClick = [this] { loadFav(list.getSelectedRow()); };
    favDeleteBtn.onClick = [this] { deleteFav(list.getSelectedRow()); };
    closeBtn.onClick = [this] { if (onClose) onClose(); };
    scanBtn.onClick = [this] { startScan(false); };
    addFolderBtn.onClick = [this] {
        chooser = std::make_unique<FileChooser>("Carpeta con IR/capturas",
            File::getSpecialLocation(File::userHomeDirectory));
        chooser->launchAsync(FileBrowserComponent::openMode
                                 | FileBrowserComponent::canSelectDirectories,
            [this](const FileChooser& fc) {
                auto f = fc.getResult();
                if (f.isDirectory())
                {
                    extraRoots.addIfNotAlreadyThere(f.getFullPathName());
                    saveSettings();
                    startScan(false);
                }
            });
    };
    auto loadSel = [this](int slot) {
        int row = list.getSelectedRow();
        if (tab == 0 && row >= 0 && row < (int) shown.size())
            loadEntry(shown[(size_t) row], slot);
    };
    loadABtn.onClick = [loadSel] { loadSel(0); };
    loadBBtn.onClick = [loadSel] { loadSel(1); };
    loadNamBtn.onClick = [loadSel] { loadSel(0); };
    toneSearchBtn.onClick = [this] { toneSearch(); };
    toneLoadBtn.onClick = [this] { toneDownloadSelected(); };
    toneRandomBtn.onClick = [this] { toneRandom(); };

    loadSettings();
    loadFavs();
    setStatus("Pulsa «Buscar en mi PC» para escanear tus carpetas. "
              "Doble clic en un IR o captura para cargarlo.");
    startTimerHz(10);
}

LibraryBrowser::~LibraryBrowser() { stopThread(4000); }

void LibraryBrowser::showTab(int t)
{
    tab = t;
    bool pc = tab == 0, tone = tab == 1, fav = tab == 2;
    scanBtn.setVisible(pc); addFolderBtn.setVisible(pc);
    searchBox.setVisible(pc); filterBox.setVisible(pc);
    loadABtn.setVisible(pc); loadBBtn.setVisible(pc); loadNamBtn.setVisible(pc);
    toneQuery.setVisible(tone); toneGearBox.setVisible(tone);
    toneSearchBtn.setVisible(tone); toneLoadBtn.setVisible(tone);
    toneRandomBtn.setVisible(tone);
    keyLabel.setVisible(tone); toneKey.setVisible(tone);
    favLoadBtn.setVisible(fav); favDeleteBtn.setVisible(fav);
    favSaveBtn.setVisible(true);
    if (tone && toneKey.getText().trim().isEmpty())
        setStatus("Tone3000 exige cuenta: pega tu clave secreta una vez (gratis en "
                  "tone3000.com > Ajustes > API Keys). Despues, buscar y el "
                  "aleatorio funcionan sin salir del plugin.");
    if (fav)
    {
        loadFavs();
        setStatus(favs.empty()
            ? "Sin favoritos todavia: cuando una combinacion te guste, pulsa "
              "«Guardar esta combinacion»."
            : String((int) favs.size()) + " combinaciones guardadas en "
              "Documentos/JH Hurtado/Favoritos. Doble clic para recargar.");
    }
    updateSavedIndicator();
    refreshList();
    resized();
}

void LibraryBrowser::paint(Graphics& g)
{
    g.fillAll(Colour(0xff0a0c0a));
    g.setColour(Colour(0xff8be000));
    g.fillRect(0, 0, getWidth(), 2);
    g.setColour(Colours::white);
    g.setFont(Font(FontOptions(20.0f, Font::bold)));
    g.drawText(tab == 0 ? "Biblioteca en mi PC"
               : tab == 1 ? "Tone3000 dentro del plugin"
                          : "Combinaciones favoritas",
               16, 10, getWidth() - 120, 28, Justification::centredLeft);
}

void LibraryBrowser::resized()
{
    auto r = getLocalBounds().reduced(12);
    auto top = r.removeFromTop(34);
    closeBtn.setBounds(top.removeFromRight(90));
    r.removeFromTop(6);
    auto tabs = r.removeFromTop(32);
    tabPcBtn.setBounds(tabs.removeFromLeft(220));
    tabs.removeFromLeft(8);
    tabToneBtn.setBounds(tabs.removeFromLeft(160));
    tabs.removeFromLeft(8);
    tabFavBtn.setBounds(tabs.removeFromLeft(160));
    r.removeFromTop(8);
    if (tab == 0)
    {
        auto row = r.removeFromTop(32);
        scanBtn.setBounds(row.removeFromLeft(200));
        row.removeFromLeft(8);
        addFolderBtn.setBounds(row.removeFromLeft(170));
        row.removeFromLeft(8);
        filterBox.setBounds(row.removeFromLeft(210));
        row.removeFromLeft(8);
        searchBox.setBounds(row);
    }
    else if (tab == 1)
    {
        keyLabel.setBounds(r.removeFromTop(18));
        toneKey.setBounds(r.removeFromTop(30));
        r.removeFromTop(6);
        auto row = r.removeFromTop(32);
        toneGearBox.setBounds(row.removeFromLeft(210));
        row.removeFromLeft(8);
        toneSearchBtn.setBounds(row.removeFromRight(200));
        row.removeFromRight(8);
        toneQuery.setBounds(row);
    }
    r.removeFromTop(8);
    auto bottom = r.removeFromBottom(64);
    statusLabel.setBounds(bottom.removeFromTop(30));
    auto btns = bottom;
    if (tab == 0)
    {
        loadABtn.setBounds(btns.removeFromLeft(170));
        btns.removeFromLeft(8);
        loadBBtn.setBounds(btns.removeFromLeft(170));
        btns.removeFromLeft(8);
        loadNamBtn.setBounds(btns.removeFromLeft(160));
    }
    else if (tab == 1)
    {
        toneRandomBtn.setBounds(btns.removeFromLeft(220));
        btns.removeFromLeft(8);
        toneLoadBtn.setBounds(btns.removeFromLeft(200));
    }
    else
    {
        favLoadBtn.setBounds(btns.removeFromLeft(200));
        btns.removeFromLeft(8);
        favDeleteBtn.setBounds(btns.removeFromLeft(200));
    }
    btns.removeFromLeft(8);
    favSaveBtn.setBounds(btns.removeFromLeft(260));
    progress.setBounds(btns.removeFromRight(220));
    list.setBounds(r);
}

void LibraryBrowser::setStatus(const String& s) { statusLabel.setText(s, dontSendNotification); }

File LibraryBrowser::cacheFile() const
{
    auto dir = File::getSpecialLocation(File::userApplicationDataDirectory)
                   .getChildFile("JH Hurtado");
    dir.createDirectory();
    return dir.getChildFile("biblioteca-pc.json");
}
File LibraryBrowser::settingsFile() const
{
    auto dir = File::getSpecialLocation(File::userApplicationDataDirectory)
                   .getChildFile("JH Hurtado");
    dir.createDirectory();
    return dir.getChildFile("ajustes.json");
}
void LibraryBrowser::loadSettings()
{
    auto v = JSON::parse(settingsFile().loadFileAsString());
    if (auto* o = v.getDynamicObject())
    {
        toneKey.setText(o->getProperty("tone3000Key").toString(), dontSendNotification);
        if (auto* arr = o->getProperty("extraRoots").getArray())
            for (auto& e : *arr) extraRoots.add(e.toString());
    }
}
void LibraryBrowser::saveSettings()
{
    DynamicObject::Ptr o = new DynamicObject();
    o->setProperty("tone3000Key", toneKey.getText().trim());
    Array<var> arr;
    for (auto& r : extraRoots) arr.add(r);
    o->setProperty("extraRoots", arr);
    settingsFile().replaceWithText(JSON::toString(var(o.get())));
}

// ---------- Escaner PC ----------
void LibraryBrowser::startScan(bool useCache)
{
    if (isThreadRunning()) return;
    if (useCache && cacheFile().existsAsFile())
    {
        entries.clear();
        auto v = JSON::parse(cacheFile().loadFileAsString());
        if (auto* arr = v.getArray())
            for (auto& e : *arr)
                if (auto* o = e.getDynamicObject())
                {
                    File f(o->getProperty("path").toString());
                    if (f.existsAsFile())
                        entries.push_back({ f, (int) o->getProperty("kind") });
                }
        refreshList();
        setStatus(String((int) entries.size())
                  + " archivos de la cache. Pulsa «Buscar en mi PC» para reescanear.");
        return;
    }
    job = 1; jobDone = false;
    progressValue = -1.0; progress.setVisible(true);
    setStatus("Escaneando tu PC (no bloquea el audio)...");
    startThread();
}

void LibraryBrowser::scanRoots()
{
    Array<File> roots;
    auto add = [&roots](const File& f) {
        if (f.isDirectory() && !roots.contains(f)) roots.add(f);
    };
    add(File::getSpecialLocation(File::userDocumentsDirectory));
    add(File::getSpecialLocation(File::userHomeDirectory).getChildFile("Downloads"));
    add(File::getSpecialLocation(File::userHomeDirectory).getChildFile("Descargas"));
    add(File::getSpecialLocation(File::userDesktopDirectory));
    add(File::getSpecialLocation(File::userMusicDirectory));
    add(File::getSpecialLocation(File::userHomeDirectory));
#if JUCE_WINDOWS
    add(File("C:\\Program Files\\Common Files\\VST3"));
    add(File("C:\\Program Files\\Common Files"));
    add(File("C:\\Program Files\\Steinberg"));
    add(File("C:\\Program Files\\REAPER"));
#endif
    for (auto& r : extraRoots) add(File(r));

    std::vector<Entry> found;
    StringArray seen;
    for (auto& root : roots)
    {
        if (threadShouldExit()) return;
        // Hogar entero seria eterno: solo 3 niveles; carpetas tipicas, 6.
        int depth = (root == File::getSpecialLocation(File::userHomeDirectory)) ? 3 : 6;
        Array<File> files;
        root.findChildFiles(files, File::findFiles, true,
                            "*.wav;*.aif;*.aiff;*.flac;*.nam");
        for (auto& f : files)
        {
            if (threadShouldExit()) return;
            auto rel = f.getRelativePathFrom(root);
            if (StringArray::fromTokens(rel, File::getSeparatorString(), "").size() > depth + 1) continue;
            auto path = f.getFullPathName();
            if (seen.contains(path)) continue;
            // Fuera muestras/loops obvios: un IR dura < 2 s y pesa poco.
            bool isNam = f.hasFileExtension("nam");
            if (!isNam && f.getSize() > 8 * 1024 * 1024) continue;
            seen.add(path);
            found.push_back({ f, isNam ? 1 : 0 });
        }
        progressValue = (double) found.size() / 1000.0;
    }
    std::sort(found.begin(), found.end(),
              [](const Entry& a, const Entry& b) {
                  return a.file.getFileName().compareIgnoreCase(b.file.getFileName()) < 0;
              });
    entries = std::move(found);
    Array<var> arr;
    for (auto& e : entries)
    {
        DynamicObject::Ptr o = new DynamicObject();
        o->setProperty("path", e.file.getFullPathName());
        o->setProperty("kind", e.kind);
        arr.add(var(o.get()));
    }
    cacheFile().replaceWithText(JSON::toString(var(arr)));
    int irs = 0, nams = 0;
    for (auto& e : entries) (e.kind == 0 ? irs : nams)++;
    jobStatus = "Escaneo terminado: " + String(irs) + " IR/cabinets y "
              + String(nams) + " capturas/amplis en tu PC. Doble clic para cargar.";
}

void LibraryBrowser::refreshList()
{
    shown.clear();
    if (tab == 0)
    {
        auto q = searchBox.getText().trim().toLowerCase();
        int filter = filterBox.getSelectedId(); // 1 todo, 2 IR, 3 NAM
        for (auto& e : entries)
        {
            if (filter == 2 && e.kind != 0) continue;
            if (filter == 3 && e.kind != 1) continue;
            if (q.isNotEmpty()
                && !e.file.getFullPathName().toLowerCase().contains(q)) continue;
            shown.push_back(e);
        }
    }
    list.updateContent();
    list.repaint();
}

int LibraryBrowser::getNumRows()
{
    return tab == 0 ? (int) shown.size()
         : tab == 1 ? (int) tones.size() : (int) favs.size();
}

void LibraryBrowser::paintListBoxItem(int row, Graphics& g, int w, int h, bool selected)
{
    if (selected) { g.setColour(Colour(0xff243312)); g.fillAll(); }
    g.setFont(Font(FontOptions(14.0f)));
    if (tab == 0 && row < (int) shown.size())
    {
        auto& e = shown[(size_t) row];
        g.setColour(e.kind == 0 ? Colour(0xffb7e26b) : Colour(0xff7ee787));
        g.drawText(e.kind == 0 ? "IR" : "NAM", 8, 0, 44, h, Justification::centredLeft);
        g.setColour(Colours::white);
        g.drawText(e.file.getFileName(), 56, 0, w / 2, h, Justification::centredLeft, true);
        g.setColour(Colour(0xff8a9782));
        g.setFont(Font(FontOptions(11.0f)));
        g.drawText(e.file.getParentDirectory().getFullPathName(),
                   56 + w / 2, 0, w / 2 - 64, h, Justification::centredLeft, true);
    }
    else if (tab == 1 && row < (int) tones.size())
    {
        auto& t = tones[(size_t) row];
        g.setColour(t.format == "ir" ? Colour(0xffb7e26b) : Colour(0xff7ee787));
        g.drawText(t.format.toUpperCase(), 8, 0, 44, h, Justification::centredLeft);
        g.setColour(Colours::white);
        g.drawText(t.title, 56, 0, w - 320, h, Justification::centredLeft, true);
        g.setColour(Colour(0xff8a9782));
        g.setFont(Font(FontOptions(11.0f)));
        g.drawText(t.gear + "  ·  " + t.creator, w - 260, 0, 252, h,
                   Justification::centredLeft, true);
    }
    else if (tab == 2 && row < (int) favs.size())
    {
        auto& f = favs[(size_t) row];
        g.setColour(Colour(0xffffd94d));
        g.drawText(CharPointer_UTF8("\xe2\x98\x85"), 8, 0, 30, h,
                   Justification::centredLeft);
        g.setColour(Colours::white);
        g.drawText(f.name, 42, 0, w - 300, h, Justification::centredLeft, true);
        g.setColour(Colour(0xff8a9782));
        g.setFont(Font(FontOptions(11.0f)));
        g.drawText(f.created + "  ·  mezcla " + String((int) (f.blend * 100))
                   + "%  ·  sala " + String((int) (f.room * 100)) + "%",
                   w - 250, 0, 242, h, Justification::centredLeft, true);
    }
}

void LibraryBrowser::selectedRowsChanged(int) {}
void LibraryBrowser::listBoxItemDoubleClicked(int row, const MouseEvent&)
{
    if (tab == 0 && row >= 0 && row < (int) shown.size())
        loadEntry(shown[(size_t) row], 0);
    else if (tab == 1)
        toneDownloadSelected();
    else if (tab == 2)
        loadFav(row);
}

void LibraryBrowser::loadEntry(const Entry& e, int irSlot)
{
    if (e.kind == 1)
    {
        if (proc.loadNamFile(e.file))
        {
            if (auto* par = proc.apvts.getParameter("ampMode"))
                par->setValueNotifyingHost(par->convertTo0to1(1.0f));
            setStatus("Captura cargada: " + e.file.getFileName()
                      + " (ampli en modo captura).");
        }
        else
            setStatus("No se pudo cargar la captura " + e.file.getFileName()
                      + ": formato no soportado o archivo danado.");
        return;
    }
    if (proc.loadIRFile(irSlot, e.file))
    {
        // La causa tipica de "no se aplica el IR": cabMode seguia en interno
        // o la cabina estaba OFF. Al cargar desde la lista, se activa todo.
        if (auto* par = proc.apvts.getParameter("cabMode"))
            par->setValueNotifyingHost(par->convertTo0to1(1.0f));
        if (auto* par = proc.apvts.getParameter("irOn"))
            par->setValueNotifyingHost(1.0f);
        setStatus("IR cargado en la ranura " + String(irSlot == 0 ? "A" : "B")
                  + ": " + e.file.getFileName() + " (cabina externa activada).");
    }
    else
        setStatus("No se pudo leer el IR " + e.file.getFileName()
                  + ": prueba con un .wav de cabina (mono o estereo, < 2 s).");
}

// ---------- Favoritos: guardar combinaciones que gustan ----------
// Persistentes en Documentos/JH Hurtado/Favoritos: favoritos.json con
// nombres y ajustes (mezcla A/B, sala, modos) y copia de los archivos
// de cada combinacion en su subcarpeta, para recargar aunque el
// original se mueva o se borre.
namespace {
File favDir()
{
    auto dir = File::getSpecialLocation(File::userDocumentsDirectory)
                   .getChildFile("JH Hurtado").getChildFile("Favoritos");
    dir.createDirectory();
    return dir;
}
float paramVal(JHHurtadoProcessor& p, const char* id, float fallback)
{
    if (auto* v = p.apvts.getRawParameterValue(id)) return v->load();
    return fallback;
}
void setParam(JHHurtadoProcessor& p, const char* id, float v)
{
    if (auto* par = p.apvts.getParameter(id))
        par->setValueNotifyingHost(par->convertTo0to1(v));
}
struct FavRec {
    String name, created, irA, irB, nam, srcIrA, srcIrB, srcNam;
    float blend = 0.5f, room = 0.15f, ampMode = 0.0f, cabMode = 1.0f;
};
std::vector<FavRec> readFavs()
{
    std::vector<FavRec> out;
    auto v = JSON::parse(favDir().getChildFile("favoritos.json").loadFileAsString());
    if (auto* arr = v.getArray())
        for (auto& e : *arr)
            if (auto* o = e.getDynamicObject())
            {
                FavRec f;
                f.name = o->getProperty("name").toString();
                f.created = o->getProperty("created").toString();
                f.irA = o->getProperty("irA").toString();
                f.irB = o->getProperty("irB").toString();
                f.nam = o->getProperty("nam").toString();
                f.srcIrA = o->getProperty("srcIrA").toString();
                f.srcIrB = o->getProperty("srcIrB").toString();
                f.srcNam = o->getProperty("srcNam").toString();
                f.blend = (float) (double) o->getProperty("blend");
                f.room = (float) (double) o->getProperty("room");
                f.ampMode = (float) (double) o->getProperty("ampMode");
                f.cabMode = (float) (double) o->getProperty("cabMode");
                out.push_back(f);
            }
    return out;
}
void writeFavs(const std::vector<FavRec>& favs)
{
    Array<var> arr;
    for (auto& f : favs)
    {
        DynamicObject::Ptr o = new DynamicObject();
        o->setProperty("name", f.name); o->setProperty("created", f.created);
        o->setProperty("irA", f.irA); o->setProperty("irB", f.irB);
        o->setProperty("nam", f.nam);
        o->setProperty("srcIrA", f.srcIrA); o->setProperty("srcIrB", f.srcIrB);
        o->setProperty("srcNam", f.srcNam);
        o->setProperty("blend", f.blend); o->setProperty("room", f.room);
        o->setProperty("ampMode", f.ampMode); o->setProperty("cabMode", f.cabMode);
        arr.add(var(o.get()));
    }
    favDir().getChildFile("favoritos.json").replaceWithText(JSON::toString(var(arr)));
}
bool favMatchesCurrent(const FavRec& f, JHHurtadoProcessor& p)
{
    auto same = [](const String& cur, const String& a, const String& b) {
        return cur == a || cur == b;
    };
    return same(p.irPath[0], f.srcIrA, f.irA)
        && same(p.irPath[1], f.srcIrB, f.irB)
        && same(p.namPath, f.srcNam, f.nam)
        && std::abs(paramVal(p, "irBlend", 0.5f) - f.blend) < 0.02f
        && std::abs(paramVal(p, "roomMix", 0.15f) - f.room) < 0.02f;
}
} // namespace

bool LibraryBrowser::currentCombinationIsSaved(JHHurtadoProcessor& p)
{
    for (auto& f : readFavs())
        if (favMatchesCurrent(f, p)) return true;
    return false;
}

String LibraryBrowser::saveCurrentCombination(JHHurtadoProcessor& p)
{
    auto favs = readFavs();
    for (auto& f : favs)
        if (favMatchesCurrent(f, p))
            return String(CharPointer_UTF8("\xe2\x98\x85 Esta combinacion ya esta "
                                          "guardada en Favoritos: ")) + f.name;
    FavRec f;
    f.created = Time::getCurrentTime().formatted("%d/%m/%Y %H:%M");
    f.srcIrA = p.irPath[0]; f.srcIrB = p.irPath[1]; f.srcNam = p.namPath;
    f.blend = paramVal(p, "irBlend", 0.5f);
    f.room = paramVal(p, "roomMix", 0.15f);
    f.ampMode = paramVal(p, "ampMode", 0.0f);
    f.cabMode = paramVal(p, "cabMode", 1.0f);
    f.name = p.irName[0] + " + " + p.irName[1];
    if (f.ampMode > 0.5f && p.namName.isNotEmpty())
        f.name = p.namName + "  |  " + f.name;
    // Copia de archivos a su subcarpeta (sobrevive a mover/borrar el original)
    auto sub = favDir().getChildFile(
        Time::getCurrentTime().formatted("%Y%m%d-%H%M%S"));
    sub.createDirectory();
    auto copyIn = [&sub](const String& src, const String& prefix) -> String {
        File s(src);
        if (src.isEmpty() || !s.existsAsFile()) return {};
        auto dst = sub.getChildFile(prefix + s.getFileName());
        return s.copyFileTo(dst) ? dst.getFullPathName() : src;
    };
    f.irA = copyIn(f.srcIrA, "A-");
    f.irB = copyIn(f.srcIrB, "B-");
    f.nam = copyIn(f.srcNam, "NAM-");
    favs.insert(favs.begin(), f);
    writeFavs(favs);
    return String(CharPointer_UTF8("\xe2\x98\x85 Guardada en Favoritos: ")) + f.name
         + " (Documentos/JH Hurtado/Favoritos).";
}

void LibraryBrowser::loadFavs()
{
    favs.clear();
    for (auto& r : readFavs())
        favs.push_back({ r.name, r.created, r.irA, r.irB, r.nam,
                         r.srcIrA, r.srcIrB, r.srcNam,
                         r.blend, r.room, r.ampMode, r.cabMode });
}

void LibraryBrowser::loadFav(int row)
{
    if (row < 0 || row >= (int) favs.size())
    {
        setStatus("Elige primero un favorito de la lista.");
        return;
    }
    auto f = favs[(size_t) row];
    String missing;
    auto loadIr = [this, &missing](int slot, const String& path) {
        if (path.isEmpty()) return;
        if (!proc.loadIRFile(slot, File(path)))
            missing += " IR" + String(slot == 0 ? "A" : "B");
    };
    loadIr(0, f.irA); loadIr(1, f.irB);
    if (f.irA.isEmpty() && f.irB.isEmpty()) proc.loadFactoryIRs();
    if (f.nam.isNotEmpty() && !proc.loadNamFile(File(f.nam)))
        missing += " captura";
    setParam(proc, "ampMode", f.ampMode);
    setParam(proc, "cabMode", f.cabMode);
    setParam(proc, "irOn", 1.0f);
    setParam(proc, "irBlend", f.blend);
    setParam(proc, "roomMix", f.room);
    updateSavedIndicator();
    setStatus(missing.isEmpty()
        ? String(CharPointer_UTF8("\xe2\x98\x85 Favorito cargado: ")) + f.name
        : "Favorito cargado a medias (falta:" + missing + "): " + f.name);
}

void LibraryBrowser::deleteFav(int row)
{
    if (row < 0 || row >= (int) favs.size())
    {
        setStatus("Elige primero un favorito de la lista para borrarlo.");
        return;
    }
    auto recs = readFavs();
    if (row >= (int) recs.size()) return;
    auto name = recs[(size_t) row].name;
    // Borra su subcarpeta de copias si esta dentro de Favoritos
    for (auto& path : { recs[(size_t) row].irA, recs[(size_t) row].irB,
                        recs[(size_t) row].nam })
    {
        auto parent = File(path).getParentDirectory();
        if (path.isNotEmpty() && parent.getParentDirectory() == favDir())
            parent.deleteRecursively();
    }
    recs.erase(recs.begin() + row);
    writeFavs(recs);
    loadFavs();
    updateSavedIndicator();
    refreshList();
    setStatus("Favorito borrado: " + name);
}

void LibraryBrowser::updateSavedIndicator()
{
    bool saved = currentCombinationIsSaved(proc);
    favSaveBtn.setButtonText(saved
        ? String(CharPointer_UTF8("\xe2\x98\x85 Combinacion guardada"))
        : "Guardar esta combinacion");
}

// ---------- Tone3000 (API oficial v1) ----------
String LibraryBrowser::httpGet(const String& url, MemoryBlock* binary, int* httpStatus)
{
    auto key = toneKey.getText().trim();
    URL u(url);
    int status = 0;
    auto opts = URL::InputStreamOptions(URL::ParameterHandling::inAddress)
                    .withConnectionTimeoutMs(20000)
                    .withStatusCode(&status)
                    .withExtraHeaders("Authorization: Bearer " + key
                                      + "\r\nAccept: application/json");
    auto stream = u.createInputStream(opts);
    if (httpStatus != nullptr) *httpStatus = status;
    if (stream != nullptr)
    {
        if (binary != nullptr)
        {
            stream->readIntoMemoryBlock(*binary);
            return {};
        }
        return stream->readEntireStreamAsString();
    }
    return {};
}

void LibraryBrowser::toneSearch()
{
    if (isThreadRunning()) return;
    if (toneKey.getText().trim().isEmpty())
    {
        setStatus("Falta tu clave de Tone3000: creala gratis en tone3000.com > "
                  "Ajustes > API Keys y pegala arriba. Sin cuenta la API no deja buscar.");
        return;
    }
    saveSettings();
    job = 2; jobDone = false;
    progressValue = -1.0; progress.setVisible(true);
    setStatus("Buscando en Tone3000...");
    startThread();
}

void LibraryBrowser::toneDownloadSelected()
{
    if (isThreadRunning()) return;
    int row = list.getSelectedRow();
    if (row < 0 || row >= (int) tones.size())
    {
        setStatus("Elige primero un tono de la lista.");
        return;
    }
    job = 3; jobDone = false;
    progressValue = -1.0; progress.setVisible(true);
    setStatus("Descargando " + tones[(size_t) row].title + " de Tone3000...");
    startThread();
}

namespace {
String toneErrorText(int status, const String& what)
{
    if (status == 401 || status == 403)
        return "Tone3000 rechaza la clave (invalida o caducada): genera una "
               "nueva en tone3000.com > Ajustes > API Keys y pegala arriba.";
    if (status == 429)
        return "Tone3000 pide esperar un poco (limite de peticiones). "
               "Prueba otra vez en un minuto.";
    if (status == 0)
        return "Sin conexion con Tone3000 al " + what
             + ": revisa internet y prueba otra vez.";
    return "Tone3000 devolvio un error (" + String(status) + ") al "
         + what + ". Prueba otra vez.";
}
} // namespace

// Busqueda en la API oficial v1 (endpoint ya verificado). Lee tambien
// descargas/valoracion si la respuesta los trae, para puntuar calidad.
std::vector<LibraryBrowser::Tone> LibraryBrowser::toneFetch(
    const String& gears, int page, int& httpStatus)
{
    auto q = URL::addEscapeChars(toneQuery.getText().trim(), true);
    auto json = httpGet("https://www.tone3000.com/api/v1/tones/search?query="
                        + q + "&page=" + String(page)
                        + "&page_size=25&sort=best-match" + gears,
                        nullptr, &httpStatus);
    std::vector<Tone> out;
    auto v = JSON::parse(json);
    if (auto* arr = v.getProperty("data", var()).getArray())
        for (auto& e : *arr)
            if (auto* o = e.getDynamicObject())
            {
                Tone t;
                t.id = o->getProperty("id").toString();
                t.title = o->getProperty("title").toString();
                t.gear = o->getProperty("gear").toString();
                t.format = o->getProperty("format").toString();
                if (auto* user = o->getProperty("user").getDynamicObject())
                    t.creator = user->getProperty("username").toString();
                for (auto* field : { "downloads_count", "download_count",
                                     "downloads", "likes_count", "rating" })
                {
                    double d = (double) o->getProperty(field);
                    if (d > 0) t.quality = jmax(t.quality, d);
                }
                if (t.id.isNotEmpty()) out.push_back(t);
            }
    return out;
}

// Descarga el primer modelo del tono a Documentos/JH Hurtado/Tone3000.
// Devuelve "" si fue bien, o el motivo en espanol.
String LibraryBrowser::toneDownloadModel(const Tone& tone, File& outFile)
{
    int status = 0;
    auto json = httpGet("https://www.tone3000.com/api/v1/models?tone_id="
                        + tone.id + "&page=1&page_size=50", nullptr, &status);
    if (status >= 400 || status == 0) return toneErrorText(status, "pedir el modelo");
    auto v = JSON::parse(json);
    String modelUrl, modelName;
    if (auto* arr = v.getProperty("data", var()).getArray())
        for (auto& e : *arr)
            if (auto* o = e.getDynamicObject())
            {
                modelUrl = o->getProperty("model_url").toString();
                modelName = o->getProperty("name").toString();
                if (modelUrl.isNotEmpty()) break;
            }
    if (modelUrl.isEmpty())
        return "«" + tone.title + "» no tiene modelo descargable con tu cuenta.";
    MemoryBlock data;
    httpGet(modelUrl, &data, &status);
    if (data.getSize() == 0) return toneErrorText(status, "descargar el modelo");
    auto dir = File::getSpecialLocation(File::userDocumentsDirectory)
                   .getChildFile("JH Hurtado").getChildFile("Tone3000");
    dir.createDirectory();
    String ext = tone.format == "ir" ? ".wav" : ".nam";
    auto safe = File::createLegalFileName(
        (modelName.isNotEmpty() ? modelName : tone.title));
    outFile = dir.getChildFile(safe + ext);
    if (!outFile.replaceWithData(data.getData(), data.getSize()))
        return "No pude guardar la descarga en " + outFile.getFullPathName();
    return {};
}

void LibraryBrowser::toneRandom()
{
    if (isThreadRunning()) return;
    if (toneKey.getText().trim().isEmpty())
    {
        setStatus("Falta tu clave de Tone3000: creala gratis en tone3000.com > "
                  "Ajustes > API Keys y pegala arriba una sola vez. Despues el "
                  "aleatorio se conecta y elige solo, sin salir del plugin.");
        return;
    }
    saveSettings();
    job = 4; jobDone = false;
    progressValue = -1.0; progress.setVisible(true);
    setStatus("Aleatorio Tone3000: conectando y eligiendo sonidos que encajen...");
    startThread();
}

void LibraryBrowser::run()
{
    if (job == 1) scanRoots();
    else if (job == 2)
    {
        String gears;
        switch (toneGearBox.getSelectedId())
        {
            case 2: gears = "&gears=cab"; break;
            case 3: gears = "&gears=amp-cab"; break;
            case 4: gears = "&gears=amp"; break;
            default: break;
        }
        int status = 0;
        tones = toneFetch(gears, 1, status);
        jobStatus = !tones.empty()
            ? String((int) tones.size()) + " tonos. Doble clic para descargar y cargar, "
              "o pulsa «Aleatorio Tone3000» y elige solo."
            : (status >= 400 || status == 0)
                ? toneErrorText(status, "buscar")
                : "Tone3000 no devolvio resultados para esa busqueda: "
                  "prueba con otra palabra o quita el filtro.";
    }
    else if (job == 3)
    {
        int row = list.getSelectedRow();
        if (row < 0 || row >= (int) tones.size()) { jobDone = true; return; }
        auto tone = tones[(size_t) row];
        File file;
        auto err = toneDownloadModel(tone, file);
        if (err.isNotEmpty()) { jobStatus = err; jobDone = true; return; }
        entries.insert(entries.begin(), { file, tone.format == "ir" ? 0 : 1 });
        jobStatus = "Descargado a " + file.getFullPathName() + " y cargado en la cadena. "
                    "Si te gusta, pulsa «Guardar esta combinacion».";
        MessageManager::callAsync([this, file, tone] {
            loadEntry({ file, tone.format == "ir" ? 0 : 1 }, 0);
            updateSavedIndicator();
        });
    }
    else if (job == 4)
    {
        // Aleatorio Tone3000: sin salir del plugin. Segun el filtro:
        //  Solo IR       -> pareja IR A (cuerpo) + B (brillo) que encaje
        //  Ampli+cabina / cabezal -> una captura de calidad al azar
        //  Todo          -> captura de cabezal + pareja IR que encaje
        // Si hay texto en el buscador, el azar es dentro de esa busqueda.
        Random rng(Time::currentTimeMillis());
        int filter = toneGearBox.getSelectedId();
        auto qualityPool = [&rng](std::vector<Tone> pool) {
            std::sort(pool.begin(), pool.end(),
                      [](const Tone& a, const Tone& b) { return a.quality > b.quality; });
            bool anyQuality = !pool.empty() && pool.front().quality > 0;
            if (anyQuality && pool.size() > 4)
                pool.resize(jmax<size_t>(4, pool.size() / 2)); // mitad buena
            for (int i = (int) pool.size() - 1; i > 0; i--)
                std::swap(pool[(size_t) i], pool[(size_t) rng.nextInt(i + 1)]);
            return pool;
        };
        auto fetchRandomPage = [this, &rng](const String& gears, int& status) {
            auto pool = toneFetch(gears, 1 + rng.nextInt(4), status);
            if (pool.empty() && status < 400 && status != 0)
                pool = toneFetch(gears, 1, status); // pagina lejana vacia
            return pool;
        };

        File namFile; Tone namTone; bool haveNam = false;
        File irFile[2]; Tone irTone[2]; bool haveIr = false;
        String firstError;

        if (filter == 1 || filter == 3 || filter == 4)
        {
            int status = 0;
            auto gears = filter == 3 ? "&gears=amp-cab" : "&gears=amp";
            auto pool = qualityPool(fetchRandomPage(gears, status));
            if (pool.empty())
                firstError = (status >= 400 || status == 0)
                    ? toneErrorText(status, "buscar capturas")
                    : "Tone3000 no devolvio capturas para esa busqueda.";
            for (auto& t : pool)
            {
                if (threadShouldExit()) return;
                if (toneDownloadModel(t, namFile).isEmpty())
                { namTone = t; haveNam = true; break; }
            }
            if (!pool.empty() && !haveNam && firstError.isEmpty())
                firstError = "Ninguna captura de la lista se pudo descargar "
                             "con tu cuenta. Prueba otra vez.";
        }
        if (filter == 1 || filter == 2)
        {
            int status = 0;
            auto pool = qualityPool(fetchRandomPage("&gears=cab", status));
            if (pool.empty() && firstError.isEmpty())
                firstError = (status >= 400 || status == 0)
                    ? toneErrorText(status, "buscar impulsos")
                    : "Tone3000 no devolvio impulsos para esa busqueda.";
            // Descarga hasta 8 candidatos y analiza el audio de verdad
            // (cuerpo/brillo/nivel), igual que el aleatorio local.
            struct Cand { Tone tone; File file; double rmsDb, low, high; };
            std::vector<Cand> cands;
            AudioFormatManager fm; fm.registerBasicFormats();
            for (auto& t : pool)
            {
                if (cands.size() >= 8 || threadShouldExit()) break;
                File f;
                if (toneDownloadModel(t, f).isNotEmpty()) continue;
                std::unique_ptr<AudioFormatReader> r(fm.createReaderFor(f));
                if (!r || r->sampleRate < 8000) continue;
                double durMs = 1000.0 * (double) r->lengthInSamples / r->sampleRate;
                if (durMs < 15.0 || durMs > 600.0) continue;
                int len = (int) std::min<long long>(r->lengthInSamples, 8192);
                AudioBuffer<float> buf((int) r->numChannels, len);
                r->read(&buf, 0, len, 0, true, true);
                double sum2 = 0; float peak = 0; int clipped = 0;
                std::vector<std::complex<float>> fft(8192);
                for (int i = 0; i < len; i++)
                {
                    float v = 0;
                    for (int ch = 0; ch < buf.getNumChannels(); ch++)
                        v += buf.getSample(ch, i) / (float) buf.getNumChannels();
                    sum2 += (double) v * v;
                    peak = jmax(peak, std::abs(v));
                    if (std::abs(v) > 0.999f) clipped++;
                    fft[(size_t) i] = v;
                }
                double rms = std::sqrt(sum2 / jmax(1, len));
                if (rms < 0.002 || peak <= 0.0f || clipped > len / 50) continue;
                jh::fft(fft, false); // misma FFT que el aleatorio local
                double low = 0, high = 0, total = 0;
                for (int i = 1; i < 4096; i++)
                {
                    double freq = i * r->sampleRate / 8192.0;
                    double mag = std::abs(fft[(size_t) i]);
                    total += mag;
                    if (freq >= 60 && freq < 300) low += mag;
                    if (freq >= 2500 && freq < 9000) high += mag;
                }
                if (total <= 0) continue;
                cands.push_back({ t, f, 20.0 * std::log10(rms + 1e-9),
                                  low / total, high / total });
            }
            if (cands.size() >= 2)
            {
                struct Pair { int a, b; double score; };
                std::vector<Pair> pairs;
                for (int i = 0; i < (int) cands.size(); i++)
                    for (int j = 0; j < (int) cands.size(); j++)
                    {
                        if (i == j) continue;
                        auto& A = cands[(size_t) i]; auto& B = cands[(size_t) j];
                        double score = (A.low - B.low) * 2.0
                                     + (B.high - A.high) * 2.0
                                     - std::abs(A.rmsDb - B.rmsDb) * 0.08;
                        if ((A.tone.id + "+" + B.tone.id) == lastRandomIds)
                            score -= 10.0; // no repetir la anterior
                        pairs.push_back({ i, j, score });
                    }
                std::sort(pairs.begin(), pairs.end(),
                          [](const Pair& x, const Pair& y) { return x.score > y.score; });
                int top = jmin((int) pairs.size(), 12);
                auto chosen = pairs[(size_t) rng.nextInt(top)];
                irTone[0] = cands[(size_t) chosen.a].tone;
                irTone[1] = cands[(size_t) chosen.b].tone;
                irFile[0] = cands[(size_t) chosen.a].file;
                irFile[1] = cands[(size_t) chosen.b].file;
                haveIr = true;
            }
            else if (cands.size() == 1)
            {
                irTone[0] = irTone[1] = cands[0].tone;
                irFile[0] = irFile[1] = cands[0].file;
                haveIr = true;
            }
            else if (firstError.isEmpty())
                firstError = "Los impulsos encontrados no se pudieron descargar "
                             "o no eran IR validos. Prueba otra vez.";
        }

        if (!haveNam && !haveIr)
        {
            jobStatus = firstError.isNotEmpty() ? firstError
                : "Aleatorio Tone3000: no encontre sonidos que encajaran. "
                  "Prueba otra vez o cambia el filtro.";
            jobDone = true;
            return;
        }
        lastRandomIds = (haveNam ? namTone.id : String())
                      + "+" + (haveIr ? irTone[0].id + "+" + irTone[1].id : String());
        String summary = "Aleatorio Tone3000: ";
        if (haveNam) summary += "captura «" + namTone.title + "»";
        if (haveNam && haveIr) summary += "  |  ";
        if (haveIr)
            summary += "IR A cuerpo «" + irTone[0].title
                     + "» + IR B brillo «" + irTone[1].title
                     + "» (mezcla A/B al 50%)";
        summary += ". Si te gusta, pulsa «Guardar esta combinacion».";
        jobStatus = summary;
        MessageManager::callAsync([this, haveNam, namFile, haveIr,
                                   f0 = irFile[0], f1 = irFile[1], summary] {
            if (haveNam) loadEntry({ namFile, 1 }, 0);
            if (haveIr)
            {
                loadEntry({ f0, 0 }, 0);
                loadEntry({ f1, 0 }, 1);
                setParam(proc, "irBlend", 0.5f);
            }
            updateSavedIndicator();
            setStatus(summary);
        });
    }
    jobDone = true;
}

void LibraryBrowser::timerCallback()
{
    static int tick = 0;
    if (++tick % 10 == 0) updateSavedIndicator(); // estrella al dia, 1 vez/s
    if (jobDone.exchange(false))
    {
        progress.setVisible(false);
        if (jobStatus.isNotEmpty()) setStatus(jobStatus);
        job = 0;
        refreshList();
    }
}
