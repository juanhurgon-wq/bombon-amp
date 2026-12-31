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
    setupBtn(toneLoadBtn);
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

    loadSettings();
    setStatus("Pulsa «Buscar en mi PC» para escanear tus carpetas. "
              "Doble clic en un IR o captura para cargarlo.");
    startTimerHz(10);
}

LibraryBrowser::~LibraryBrowser() { stopThread(4000); }

void LibraryBrowser::showTab(int t)
{
    tab = t;
    bool pc = tab == 0;
    scanBtn.setVisible(pc); addFolderBtn.setVisible(pc);
    searchBox.setVisible(pc); filterBox.setVisible(pc);
    loadABtn.setVisible(pc); loadBBtn.setVisible(pc); loadNamBtn.setVisible(pc);
    toneQuery.setVisible(!pc); toneGearBox.setVisible(!pc);
    toneSearchBtn.setVisible(!pc); toneLoadBtn.setVisible(!pc);
    keyLabel.setVisible(!pc); toneKey.setVisible(!pc);
    if (!pc && toneKey.getText().trim().isEmpty())
        setStatus("Tone3000 exige cuenta: pega tu clave secreta (gratis en "
                  "tone3000.com > Ajustes > API Keys) y busca sin abrir la web.");
    refreshList();
    resized();
}

void LibraryBrowser::paint(Graphics& g)
{
    g.fillAll(Colour(0xff1b1b1d));
    g.setColour(Colour(0xffff9f2e));
    g.fillRect(0, 0, getWidth(), 2);
    g.setColour(Colours::white);
    g.setFont(Font(FontOptions(20.0f, Font::bold)));
    g.drawText(tab == 0 ? "Biblioteca en mi PC" : "Tone3000 dentro del plugin",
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
    else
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
        loadABtn.setBounds(btns.removeFromLeft(190));
        btns.removeFromLeft(8);
        loadBBtn.setBounds(btns.removeFromLeft(190));
        btns.removeFromLeft(8);
        loadNamBtn.setBounds(btns.removeFromLeft(190));
    }
    else
        toneLoadBtn.setBounds(btns.removeFromLeft(240));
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
    return tab == 0 ? (int) shown.size() : (int) tones.size();
}

void LibraryBrowser::paintListBoxItem(int row, Graphics& g, int w, int h, bool selected)
{
    if (selected) { g.setColour(Colour(0xff3a2c1c)); g.fillAll(); }
    g.setFont(Font(FontOptions(14.0f)));
    if (tab == 0 && row < (int) shown.size())
    {
        auto& e = shown[(size_t) row];
        g.setColour(e.kind == 0 ? Colour(0xffffc37a) : Colour(0xff7ee787));
        g.drawText(e.kind == 0 ? "IR" : "NAM", 8, 0, 44, h, Justification::centredLeft);
        g.setColour(Colours::white);
        g.drawText(e.file.getFileName(), 56, 0, w / 2, h, Justification::centredLeft, true);
        g.setColour(Colour(0xffa49c90));
        g.setFont(Font(FontOptions(11.0f)));
        g.drawText(e.file.getParentDirectory().getFullPathName(),
                   56 + w / 2, 0, w / 2 - 64, h, Justification::centredLeft, true);
    }
    else if (tab == 1 && row < (int) tones.size())
    {
        auto& t = tones[(size_t) row];
        g.setColour(t.format == "ir" ? Colour(0xffffc37a) : Colour(0xff7ee787));
        g.drawText(t.format.toUpperCase(), 8, 0, 44, h, Justification::centredLeft);
        g.setColour(Colours::white);
        g.drawText(t.title, 56, 0, w - 320, h, Justification::centredLeft, true);
        g.setColour(Colour(0xffa49c90));
        g.setFont(Font(FontOptions(11.0f)));
        g.drawText(t.gear + "  ·  " + t.creator, w - 260, 0, 252, h,
                   Justification::centredLeft, true);
    }
}

void LibraryBrowser::selectedRowsChanged(int) {}
void LibraryBrowser::listBoxItemDoubleClicked(int row, const MouseEvent&)
{
    if (tab == 0 && row >= 0 && row < (int) shown.size())
        loadEntry(shown[(size_t) row], 0);
    else if (tab == 1)
        toneDownloadSelected();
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

// ---------- Tone3000 (API oficial v1) ----------
String LibraryBrowser::httpGet(const String& url, MemoryBlock* binary)
{
    auto key = toneKey.getText().trim();
    URL u(url);
    auto opts = URL::InputStreamOptions(URL::ParameterHandling::inAddress)
                    .withConnectionTimeoutMs(20000)
                    .withExtraHeaders("Authorization: Bearer " + key
                                      + "\r\nAccept: application/json");
    if (auto stream = u.createInputStream(opts))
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
        auto q = URL::addEscapeChars(toneQuery.getText().trim(), true);
        auto json = httpGet("https://www.tone3000.com/api/v1/tones/search?query="
                            + q + "&page=1&page_size=25&sort=best-match" + gears);
        tones.clear();
        auto v = JSON::parse(json);
        var data = v.getProperty("data", var());
        if (auto* arr = data.getArray())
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
                    if (t.id.isNotEmpty()) tones.push_back(t);
                }
        jobStatus = tones.empty()
            ? "Tone3000 no devolvio resultados (revisa la clave o la busqueda)."
            : String((int) tones.size()) + " tonos. Doble clic para descargar y cargar.";
    }
    else if (job == 3)
    {
        int row = list.getSelectedRow();
        if (row < 0 || row >= (int) tones.size()) { jobDone = true; return; }
        auto tone = tones[(size_t) row];
        auto json = httpGet("https://www.tone3000.com/api/v1/models?tone_id="
                            + tone.id + "&page=1&page_size=50");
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
        {
            jobStatus = "Ese tono no tiene modelo descargable con tu cuenta.";
            jobDone = true;
            return;
        }
        MemoryBlock data;
        httpGet(modelUrl, &data);
        if (data.getSize() == 0)
        {
            jobStatus = "La descarga de Tone3000 fallo (red o clave).";
            jobDone = true;
            return;
        }
        auto dir = File::getSpecialLocation(File::userDocumentsDirectory)
                       .getChildFile("JH Hurtado").getChildFile("Tone3000");
        dir.createDirectory();
        String ext = tone.format == "ir" ? ".wav" : ".nam";
        auto safe = File::createLegalFileName(
            (modelName.isNotEmpty() ? modelName : tone.title));
        auto file = dir.getChildFile(safe + ext);
        file.replaceWithData(data.getData(), data.getSize());
        // Cargar en el hilo de mensajes via timer: guardar como entrada
        entries.insert(entries.begin(), { file, tone.format == "ir" ? 0 : 1 });
        jobStatus = "Descargado a " + file.getFullPathName() + " y cargado en la cadena.";
        MessageManager::callAsync([this, file, tone] {
            loadEntry({ file, tone.format == "ir" ? 0 : 1 }, 0);
        });
    }
    jobDone = true;
}

void LibraryBrowser::timerCallback()
{
    if (jobDone.exchange(false))
    {
        progress.setVisible(false);
        if (jobStatus.isNotEmpty()) setStatus(jobStatus);
        job = 0;
        refreshList();
    }
}
