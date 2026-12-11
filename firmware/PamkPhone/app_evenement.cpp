// Fiche d'un événement créé sur le téléphone (25/11/2026) : titre, lieu, date, « toute la journée »,
// heures de début et de fin. Les événements restent sur le téléphone (evenements.json, via Agenda),
// à part de l'agenda iCal : la synchro ne les touche pas.
// Même mise en page et mêmes réglages que la fiche d'une tâche (Saisie::, dans app_taches.cpp) ;
// un événement qu'on vient de créer a Annuler / Ajouter en bas, un événement existant
// enregistre chaque changement tout de suite et a « Supprimer l'événement ».
#include "app.h"
#include "systeme.h"
#include "ui.h"
#include "horloge.h"
#include "agenda.h"
#include "langue.h"

namespace {

enum Code {
  E_TITRE, E_LIEU, E_DATE, E_DATE_MOINS, E_DATE_PLUS, E_JOURNEE,
  E_DEBUT_SAISIR, E_DEBUT_MOINS_H, E_DEBUT_PLUS_H, E_DEBUT_MOINS_M, E_DEBUT_PLUS_M, E_DEBUT_RAPIDE,
  E_FIN_SAISIR, E_FIN_MOINS_H, E_FIN_PLUS_H, E_FIN_MOINS_M, E_FIN_PLUS_M, E_FIN_EFFACER, E_FIN_RAPIDE,
  E_SUPPRIMER, E_ANNULER, E_AJOUTER,
};

// Le début n'a pas de bouton « Effacer » (sans heure, c'est « Toute la journée ») ; la fin peut rester inconnue.
const Saisie::CodesHeure CODES_DEBUT = {E_DEBUT_SAISIR, E_DEBUT_MOINS_H, E_DEBUT_PLUS_H, E_DEBUT_MOINS_M,
                                        E_DEBUT_PLUS_M, -1, E_DEBUT_RAPIDE};
const Saisie::CodesHeure CODES_FIN = {E_FIN_SAISIR, E_FIN_MOINS_H, E_FIN_PLUS_H, E_FIN_MOINS_M,
                                      E_FIN_PLUS_M, E_FIN_EFFACER, E_FIN_RAPIDE};

const int FICHE_Y = CONTENU_Y + 12;   // comme la fiche d'une tâche
const int TITRE_H = 96;
const int LIEU_H = 66;
const int BAS_Y = 856;                // Annuler / Ajouter ou Supprimer
const int DUREE_DEFAUT = 60;          // minutes

class AppEvenement : public App {
 public:
  IdApp id() const override { return APP_EVENEMENT; }
  bool reprendreApresVeille() const override { return false; }

  // Événement existant : lu dans l'agenda du téléphone.
  void choisir(uint32_t id) {
    m_nouveau = false;
    m_trouve = Agenda::evenementLocal(id, m_ev);
  }

  // Nouvel événement : rien n'est enregistré avant « Ajouter ».
  void preparer(int date, const char* titre) {
    m_nouveau = true;
    m_trouve = true;
    memset(&m_ev, 0, sizeof(m_ev));
    m_ev.date = date;
    strncpy(m_ev.titre, titre ? titre : "", sizeof(m_ev.titre) - 1);
    // Aujourd'hui : la prochaine heure pleine ; un autre jour : 9:00. Une heure par défaut.
    int debut = 9 * 60;
    if (Horloge::valide() && date == Horloge::aujourdhui()) {
      struct tm t;
      Horloge::locale(t);
      debut = mini(23 * 60, (t.tm_hour + 1) * 60);
    }
    m_ev.debut = (int16_t)debut;
    m_ev.fin = (int16_t)mini(1439, debut + DUREE_DEFAUT);
    m_memDebut = m_ev.debut;
    m_memFin = m_ev.fin;
  }

  void dessiner() override {
    UI::barreTitre(m_nouveau ? "Nouvel événement" : "Événement", true);
    if (!m_trouve) {
      UI::messageVide(300, "Événement introuvable", "Il a peut-être été supprimé.");
      return;
    }
    int y = FICHE_Y;

    // Titre (toucher pour le modifier)
    Dessin::chanfrein(MARGE, y, ECRAN_L - 2 * MARGE, TITRE_H, CHANFREIN, 2, GRIS);
    Dessin::texteTronque(F_GRAS, MARGE + 20, y + 44, ECRAN_L - 2 * MARGE - 40, m_ev.titre, NOIR);
    Dessin::texte(F_PETITE, MARGE + 20, y + TITRE_H - 18, "Toucher pour modifier", GRIS);
    UI::zone(boite(MARGE, y, ECRAN_L - 2 * MARGE, TITRE_H), E_TITRE);
    y += TITRE_H + 12;

    // Lieu (facultatif), dans un cadre comme la description d'une tâche
    const Boite bLieu = boite(MARGE, y, ECRAN_L - 2 * MARGE, LIEU_H);
    Dessin::chanfrein(bLieu.x, bLieu.y, bLieu.l, bLieu.h, 10, 2, GRIS);
    if (m_ev.lieu[0]) Dessin::texteTronque(F_TEXTE, bLieu.x + 16, bLieu.y + 41, bLieu.l - 32, m_ev.lieu, NOIR);
    else Dessin::texte(F_TEXTE, bLieu.x + 16, bLieu.y + 41, "Ajouter un lieu...", GRIS);
    UI::zone(bLieu, E_LIEU);
    y += LIEU_H + 10;

    // Date : - / + 1 jour et choix rapides
    Saisie::etiquette(y, "Date");
    char d[24];
    Horloge::texteDateRelative(d, sizeof(d), m_ev.date);
    Saisie::valeurAvecFleches(y, d, E_DATE_MOINS, E_DATE_PLUS);
    static const char* const DATES[4] = {"Auj.", "Demain", "+7 j", "+30 j"};
    const int auj = Horloge::aujourdhui();
    int choisi = -1;
    for (int i = 0; i < 4; i++) if (m_ev.date == Horloge::ajouterJours(auj, DECALAGES[i])) choisi = i;
    Saisie::choixRapides(y + Saisie::VALEUR_H + 2, DATES, E_DATE, choisi);
    y += Saisie::BLOC_H;

    // Toute la journée, sinon début et fin
    UI::ligneInterrupteur(y, "Toute la journée", m_ev.debut < 0, E_JOURNEE);
    y += 84 + 8;
    if (m_ev.debut >= 0) {
      Saisie::blocHeure(y, "Début", m_ev.debut, CODES_DEBUT);
      y += Saisie::BLOC_H;
      Saisie::blocHeure(y, "Fin", m_ev.fin, CODES_FIN);
    }

    // Bas de la fiche
    if (m_nouveau) {
      const int l = (ECRAN_L - 2 * MARGE - 16) / 2;
      UI::bouton(boite(MARGE, BAS_Y, l, 68), "Annuler", E_ANNULER, 0, STYLE_DISCRET);
      UI::bouton(boite(MARGE + l + 16, BAS_Y, l, 68), "Ajouter", E_AJOUTER, 0, STYLE_PLEIN);
    } else {
      UI::bouton(boite(MARGE, BAS_Y, ECRAN_L - 2 * MARGE, 68), "Supprimer l'événement", E_SUPPRIMER);
    }
  }

  void action(int code, int arg) override {
    if (!m_trouve) return;
    const int auj = Horloge::aujourdhui();
    switch (code) {
      case E_TITRE:
        Systeme::ouvrir(appClavier("Modifier l'événement", m_ev.titre, sizeof(m_ev.titre) - 1, SAISIE_LIGNE, rappelTitre, this));
        return;
      case E_LIEU:
        Systeme::ouvrir(appClavier("Lieu", m_ev.lieu, sizeof(m_ev.lieu) - 1, SAISIE_LIGNE, rappelLieu, this));
        return;
      case E_DATE:
        m_ev.date = Horloge::ajouterJours(auj, DECALAGES[borner(arg, 0, 3)]);
        break;
      case E_DATE_MOINS:
        m_ev.date = Horloge::ajouterJours(m_ev.date, -1);
        break;
      case E_DATE_PLUS:
        m_ev.date = Horloge::ajouterJours(m_ev.date, 1);
        break;
      case E_JOURNEE:
        if (m_ev.debut >= 0) {   // garde les heures pour le cas où on revient en arrière
          m_memDebut = m_ev.debut;
          m_memFin = m_ev.fin;
          m_ev.debut = -1;
          m_ev.fin = -1;
        } else {
          m_ev.debut = m_memDebut >= 0 ? m_memDebut : 9 * 60;
          m_ev.fin = m_memFin > m_ev.debut ? m_memFin : (int16_t)mini(1439, m_ev.debut + DUREE_DEFAUT);
        }
        break;
      case E_DEBUT_SAISIR:
        ouvrirSaisieHeure(m_ev.debut, rappelDebut);
        return;
      case E_DEBUT_RAPIDE:
        changerDebut(Saisie::heureRapide(arg));
        break;
      case E_DEBUT_MOINS_H: case E_DEBUT_PLUS_H: case E_DEBUT_MOINS_M: case E_DEBUT_PLUS_M:
        changerDebut(Saisie::heureDecalee(m_ev.debut, code, CODES_DEBUT));
        break;
      case E_FIN_SAISIR:
        ouvrirSaisieHeure(m_ev.fin, rappelFin);
        return;
      case E_FIN_RAPIDE:
        if (!changerFin(Saisie::heureRapide(arg))) return;
        break;
      case E_FIN_MOINS_H: case E_FIN_PLUS_H: case E_FIN_MOINS_M: case E_FIN_PLUS_M:
        if (!changerFin(Saisie::heureDecalee(m_ev.fin, code, CODES_FIN))) return;
        break;
      case E_FIN_EFFACER:
        m_ev.fin = -1;
        break;
      case E_SUPPRIMER:
        Systeme::ouvrir(appDialogue("Supprimer l'événement ?", m_ev.titre, "Supprimer", rappelSuppression, this));
        return;
      case E_ANNULER:   // rien n'a été enregistré
        m_nouveau = false;
        m_trouve = false;
        Systeme::retour();
        return;
      case E_AJOUTER: {
        const uint32_t id = Agenda::ajouterLocal(m_ev);
        if (!id) {
          Systeme::notifier("Agenda plein : 100 événements au plus");
          return;
        }
        m_nouveau = false;
        m_ev.id = id;
        Systeme::retour();
        Systeme::notifier("Événement ajouté");
        return;
      }
      default:
        return;
    }
    enregistrer();
    Systeme::redessiner();
  }

  // Volume + / − : jour suivant / précédent, comme la fiche d'une tâche
  bool bouton(Bouton b) override {
    if (!m_trouve) return true;
    m_ev.date = Horloge::ajouterJours(m_ev.date, b == BOUTON_PLUS ? 1 : -1);
    enregistrer();
    Systeme::redessiner();
    return true;
  }

 private:
  static const int DECALAGES[4];
  Evenement m_ev = {};
  bool m_nouveau = false;
  bool m_trouve = false;
  int16_t m_memDebut = -1, m_memFin = -1;   // heures d'avant « Toute la journée »

  // Événement existant : chaque changement est enregistré tout de suite.
  void enregistrer() {
    if (!m_nouveau) Agenda::modifierLocal(m_ev);
  }

  // Nouveau début : la durée est gardée (la fin reste dans la journée).
  void changerDebut(int debut) {
    if (debut < 0) return;
    if (m_ev.fin >= 0) {
      const int fin = debut + (m_ev.fin - m_ev.debut);
      m_ev.fin = (int16_t)(fin <= 1439 ? fin : (debut < 1439 ? 1439 : -1));
    }
    m_ev.debut = (int16_t)debut;
  }

  // Nouvelle fin : refusée si elle n'est pas après le début.
  bool changerFin(int fin) {
    if (fin < 0) return false;
    if (fin <= m_ev.debut) {
      Systeme::notifier("La fin doit être après le début");
      return false;
    }
    m_ev.fin = (int16_t)fin;
    return true;
  }

  void ouvrirSaisieHeure(int minutes, RappelSaisie rappel) {
    char init[12] = "";
    if (minutes >= 0) snprintf(init, sizeof(init), "%d:%02d", minutes / 60, minutes % 60);
    Systeme::ouvrir(appClavier("Heure (ex: 7:15 ou 14h30)", init, 8, SAISIE_LIGNE, rappel, this));
  }

  static void rappelTitre(bool ok, const char* texte, void* ctx) {
    AppEvenement* moi = static_cast<AppEvenement*>(ctx);
    if (!ok || !texte || !*texte) return;
    strncpy(moi->m_ev.titre, texte, sizeof(moi->m_ev.titre) - 1);
    moi->m_ev.titre[sizeof(moi->m_ev.titre) - 1] = 0;
    moi->enregistrer();
  }

  static void rappelLieu(bool ok, const char* texte, void* ctx) {
    AppEvenement* moi = static_cast<AppEvenement*>(ctx);
    if (!ok) return;
    strncpy(moi->m_ev.lieu, texte ? texte : "", sizeof(moi->m_ev.lieu) - 1);
    moi->m_ev.lieu[sizeof(moi->m_ev.lieu) - 1] = 0;
    moi->enregistrer();
  }

  static void rappelDebut(bool ok, const char* texte, void* ctx) {
    AppEvenement* moi = static_cast<AppEvenement*>(ctx);
    int m;
    if (!ok || !texte || !*texte || !Saisie::lireHeure(texte, m)) return;
    moi->changerDebut(m);
    moi->enregistrer();
    Systeme::redessiner();
  }

  static void rappelFin(bool ok, const char* texte, void* ctx) {
    AppEvenement* moi = static_cast<AppEvenement*>(ctx);
    int m;
    if (!ok || !texte || !*texte || !Saisie::lireHeure(texte, m)) return;
    if (!moi->changerFin(m)) return;
    moi->enregistrer();
    Systeme::redessiner();
  }

  static void rappelSuppression(bool oui, void* ctx) {
    AppEvenement* moi = static_cast<AppEvenement*>(ctx);
    if (!oui) return;
    Agenda::supprimerLocal(moi->m_ev.id);
    moi->m_trouve = false;
    Systeme::retour();   // ferme la fiche
    Systeme::notifier("Événement supprimé");
  }
};

const int AppEvenement::DECALAGES[4] = {0, 1, 7, 30};

AppEvenement g_evenement;

void rappelNouvelEvenement(bool ok, const char* texte, void* ctx) {
  const int date = (int)(intptr_t)ctx;
  if (!ok || !texte || !*texte) return;
  g_evenement.preparer(date, texte);
  Systeme::ouvrir(&g_evenement);   // fiche en mode création (Annuler / Ajouter)
}

}  // namespace

App* appEvenement(uint32_t id) {
  g_evenement.choisir(id);
  return &g_evenement;
}

void ajouterEvenementAuClavier(int date) {
  Systeme::ouvrir(appClavier("Nouvel événement", "", sizeof(((Evenement*)nullptr)->titre) - 1, SAISIE_LIGNE,
                             rappelNouvelEvenement, (void*)(intptr_t)date));
}
