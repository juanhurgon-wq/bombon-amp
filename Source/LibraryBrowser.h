#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"

// Ventana integrada con dos pestanas:
//  1) "Mi PC": escanea carpetas tipicas buscando IR/cabinets (.wav/.aif/.flac)
//     y capturas/amplificadores (.nam), lista con buscador y filtro, clic
//     para cargar. Escaneo en hilo aparte con progreso y cache en disco.
//  2) "Tone3000": buscador contra la API oficial v1 de Tone3000
//     (https://www.tone3000.com/api). La API exige cuenta: Juan pega su
//     clave secreta o token de acceso (se guarda solo en su PC, en la
//     carpeta de datos de la aplicacion, nunca viaja en la sesion).
//     Buscar -> elegir tono -> descargar modelo -> cargar en la cadena.
class LibraryBrowser : public juce::Component,
                       private juce::ListBoxModel,
                       private juce::Thread,
                       private juce::Timer
{
public:
    explicit LibraryBrowser(JHHurtadoProcessor& p);
    ~LibraryBrowser() override;
    void showTab(int tab); // 0 = Mi PC, 1 = Tone3000, 2 = Favoritos
    // Favoritos: guarda la combinacion actual (IR A/B, captura, mezcla,
    // sala) copiando los archivos a Documentos/JH Hurtado/Favoritos.
    // Lo usa tambien el boton del editor junto al aleatorio local.
    static juce::String saveCurrentCombination(JHHurtadoProcessor& p);
    static bool currentCombinationIsSaved(JHHurtadoProcessor& p);
    void paint(juce::Graphics&) override;
    void resized() override;
    std::function<void()> onClose;

private:
    struct Entry { juce::File file; int kind; }; // 0 IR, 1 NAM
    struct Tone { juce::String id, title, gear, format, creator;
                  double quality = 0.0; }; // descargas/valoracion si la API los da
    struct Fav { juce::String name, created, irA, irB, nam; // copias en Favoritos
                 juce::String srcIrA, srcIrB, srcNam;        // origen (para casar)
                 float blend = 0.5f, room = 0.15f, ampMode = 0.0f, cabMode = 1.0f; };

    // ListBoxModel
    int getNumRows() override;
    void paintListBoxItem(int row, juce::Graphics&, int w, int h, bool selected) override;
    void listBoxItemDoubleClicked(int row, const juce::MouseEvent&) override;
    void selectedRowsChanged(int lastRowSelected) override;

    void run() override;          // hilo: escaneo PC o peticiones Tone3000
    void timerCallback() override;
    void setStatus(const juce::String& s);
    void refreshList();
    void loadEntry(const Entry& e, int irSlot);
    void startScan(bool useCache);
    void scanRoots();
    juce::File cacheFile() const;
    juce::File settingsFile() const;
    void loadSettings();
    void saveSettings();
    void toneSearch();
    void toneDownloadSelected();
    void toneRandom(); // aleatorio Tone3000: conecta, elige, descarga y carga
    void loadFavs();
    void loadFav(int row);
    void deleteFav(int row);
    void updateSavedIndicator();
    // Helpers del hilo de red (API oficial v1 ya verificada):
    std::vector<Tone> toneFetch(const juce::String& gears, int page, int& httpStatus);
    juce::String toneDownloadModel(const Tone& tone, juce::File& outFile);
    juce::String httpGet(const juce::String& url, juce::MemoryBlock* binary = nullptr,
                         int* httpStatus = nullptr);

    JHHurtadoProcessor& proc;
    int tab = 0;
    juce::TextButton tabPcBtn { "Mi PC: IR y amplis" }, tabToneBtn { "Tone3000" },
                     closeBtn { "Cerrar" }, scanBtn { "Buscar en mi PC" },
                     addFolderBtn { "Anadir carpeta..." },
                     loadABtn { "Cargar como IR A" }, loadBBtn { "Cargar como IR B" },
                     loadNamBtn { "Cargar captura" },
                     toneSearchBtn { "Buscar en Tone3000" },
                     toneLoadBtn { "Descargar y cargar" },
                     toneRandomBtn { "Aleatorio Tone3000" },
                     tabFavBtn { "Favoritos" },
                     favSaveBtn { "Guardar esta combinacion" },
                     favLoadBtn { "Cargar favorito" },
                     favDeleteBtn { "Borrar favorito" };
    juce::TextEditor searchBox, toneQuery, toneKey;
    juce::ComboBox filterBox, toneGearBox;
    juce::Label statusLabel, keyLabel;
    juce::ListBox list;
    juce::ProgressBar progress;
    double progressValue = 0.0;

    std::vector<Entry> entries, shown;
    std::vector<Tone> tones;
    std::vector<Fav> favs;
    juce::StringArray extraRoots;
    std::atomic<int> job { 0 }; // 0 nada, 1 escaneo, 2 buscar, 3 descargar, 4 aleatorio
    juce::String lastRandomIds; // para no repetir la misma combinacion
    std::atomic<bool> jobDone { false };
    juce::String jobStatus;
    std::unique_ptr<juce::FileChooser> chooser;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(LibraryBrowser)
};
