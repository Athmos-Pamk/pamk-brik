// Base commune des applications et accès aux instances.
#pragma once
#include "config.h"
#include "boutons.h"
#include "minuteries.h"

enum IdApp : uint8_t {
  APP_ACCUEIL, APP_MENU, APP_TACHES, APP_TACHE, APP_NOTES, APP_NOTE, APP_POMODORO,
  APP_CALENDRIER, APP_CALCULATRICE, APP_REGLAGES, APP_CLAVIER, APP_DIALOGUE, APP_ALERTE,
  // 28/10/2026
  APP_RECHERCHE, APP_BILAN, APP_ASSISTANT, APP_ACCES,
  APP_VOLET, APP_METEO, APP_HABITUDES, APP_ZEN, APP_CONVERTISSEUR,
  // 25/11/2026
  APP_EVENEMENT,
};

class App {
 public:
  virtual ~App() {}
  virtual IdApp id() const = 0;
  virtual void entrer() {}                           // l'appli devient visible
  virtual void dessiner() = 0;                       // dessine tout sauf la barre d'état
  virtual void action(int code, int arg) { (void)code; (void)arg; }
  virtual void appuiLong(int code, int arg) { action(code, arg); }
  virtual void toucherLibre(int x, int y) { (void)x; (void)y; }   // toucher hors des zones
  virtual bool bouton(Bouton b) { (void)b; return false; }       // volume + / − (appui court)
  virtual void glisser(int dx, int dy);              // défaut : pages (haut/bas) via bouton()
  virtual bool retour();                             // défaut : Systeme::retour()
  virtual void seconde() {}
  virtual void minute() {}
  virtual bool barreEtat() const { return true; }
  virtual bool afficherHeure() const { return true; }
  virtual bool modale() const { return false; }      // dessinée par-dessus l'appli précédente
  virtual bool reprendreApresVeille() const { return true; }
  virtual uint32_t delaiVeilleMs(uint32_t defaut) const { return defaut; }
};

// Accès aux applications (une instance chacune)
App* appAccueil();
App* appMenu();
App* appTaches();
App* appTache(const char* id, bool nouvelle = false);   // nouvelle : juste créée (Annuler / Ajouter)
App* appNotes();
App* appNote(const char* id);
App* appPomodoro();
App* appCalendrier();
App* appCalculatrice();
App* appReglages();
enum PageReglages : uint8_t {
  PAGE_PRINCIPALE, PAGE_WIFI, PAGE_WIFI_SCAN, PAGE_HEURE, PAGE_ECRAN, PAGE_MIRE, PAGE_ENERGIE,
  PAGE_POMODORO, PAGE_BOUTONS, PAGE_APROPOS, PAGE_DONNEES,
};
App* appReglagesPage(PageReglages page);   // ouvre directement une page des réglages
App* appAlerte(Alerte a);
App* appParId(uint8_t id);   // pour rouvrir l'appli après la veille

// 28/10/2026
App* appRecherche();                  // app_recherche.cpp : tâches et notes
App* appBilan();                      // app_bilan.cpp : bilan de la semaine
App* appAssistant();                  // app_assistant.cpp : premier démarrage guidé
App* appAcces();                      // app_acces.cpp : page web et mise à jour depuis l'ordinateur
App* appVolet();                      // app_volet.cpp : volet déroulant réglages rapides
App* appMeteo();                      // app_meteo.cpp : prévisions météo locales
App* appHabitudes();                  // app_habitudes.cpp : suivi d'habitudes et rituels quotidiens
App* appZen();                        // app_zen.cpp : respiration et cohérence cardiaque
App* appConvertisseur();              // app_convertisseur.cpp : conversions d'unités
App* appAlerteRappel(const char* idTache);   // app_alerte.cpp : rappel d'une tâche (id() = APP_ALERTE)

// Saisie au clavier et confirmation (applis modales)
enum ModeSaisie : uint8_t { SAISIE_LIGNE, SAISIE_TEXTE, SAISIE_MOT_DE_PASSE };
typedef void (*RappelSaisie)(bool valide, const char* texte, void* contexte);
typedef void (*RappelConfirmation)(bool oui, void* contexte);
App* appClavier(const char* titre, const char* initial, int maxOctets, ModeSaisie mode,
                RappelSaisie rappel, void* contexte);
App* appDialogue(const char* titre, const char* message, const char* oui,
                 RappelConfirmation rappel, void* contexte);

// Partagé entre Tâches et Calendrier (défini dans app_taches.cpp)
void dessinerLigneTache(int y, int index, int codeCocher, int codeOuvrir);
void ajouterTacheAuClavier(int echeance);

// 25/11/2026 : événements créés sur le téléphone (app_evenement.cpp)
App* appEvenement(uint32_t id);                         // fiche d'un événement existant
void ajouterEvenementAuClavier(int date);               // titre au clavier, puis la fiche (Annuler / Ajouter)

// Morceaux de la fiche d'une tâche, repris par la fiche d'un événement (définis dans app_taches.cpp).
namespace Saisie {
constexpr int VALEUR_H = 54;                            // ligne « libellé ... valeur »
constexpr int RAPIDES_H = 48;                           // rangée de choix rapides
constexpr int BLOC_H = VALEUR_H + 2 + RAPIDES_H + 10;   // une valeur et sa rangée
// Codes d'une ligne d'heure. effacer < 0 : pas de bouton « Effacer ».
// rapide : choix 8:00 / 12:00 / 18:00 (arg 1, 2, 3) quand aucune heure n'est réglée.
struct CodesHeure { int saisir, moinsH, plusH, moinsM, plusM, effacer, rapide; };
void etiquette(int y, const char* libelle);
void aucune(int y);
void valeurAvecFleches(int y, const char* valeur, int codeMoins, int codePlus);
void choixRapides(int y, const char* const* libelles, int code, int choisi);
void blocHeure(int y, const char* libelle, int minutes, const CodesHeure& c);   // minutes < 0 : pas d'heure
int heureRapide(int arg);                               // arg 1..3 du code « rapide »
int heureDecalee(int minutes, int code, const CodesHeure& c);   // −1h, +1h, −15m, +15m ; -1 si autre code
bool lireHeure(const char* texte, int& minutes);        // « 7:15 », « 14h30 », « 9 » ; sinon notifie, false
}  // namespace Saisie
