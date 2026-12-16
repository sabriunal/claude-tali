/*
 * Gyatzee: Gnomified Yahtzee game.
 * (C) 1998 the Free Software Foundation
 *
 * File:   setup.c
 *
 * Author: Scott Heavner
 *
 *   Contains parser for command line arguments and 
 *   code for properties window.
 *
 *   Variables are exported in gyahtzee.h
 *
 *   This file is largely based upon GTT code by Eckehard Berns.
 *
 *   This program is free software; you can redistribute it and/or modify
 *   it under the terms of the GNU General Public License as published by
 *   the Free Software Foundation; either version 2 of the License, or
 *   (at your option) any later version.
 *
 *   This program is distributed in the hope that it will be useful,
 *   but WITHOUT ANY WARRANTY; without even the implied warranty of
 *   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *   GNU General Public License for more details.
 *
 *   You should have received a copy of the GNU General Public License
 *   along with this program; if not, write to the Free Software
 *   Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307  USA
 */
#include <string.h>

#include <glib/gi18n.h>
#include <adwaita.h>

#include "yahtzee.h"
#include "gyahtzee.h"

static GtkWidget *setupdialog = NULL;
static GtkWidget *HumanSpinner, *ComputerSpinner;
static GtkWidget *DelaySwitch;
static GtkWidget *SkillCombo;
static GtkWidget *GameTypeCombo;
static GtkWidget *PlayerNames[MAX_NUMBER_OF_PLAYERS];

static int OriginalNumberOfComputers = -1;
static int OriginalNumberOfHumans = -1;
static GameType NewGameType  = GAME_YAHTZEE;

extern int NUM_TRIALS;

extern GSettings *settings;
extern GtkWidget *window;

typedef struct game_type_table_t {
    GameType type;
    const gchar *name;
} GameTypeTable;

static GameTypeTable game_type_table[] = {
    { GAME_YAHTZEE, "Regular" },
    { GAME_KISMET,  "Colors"  }
};

#define GAME_TYPE_TABLE_SIZE (sizeof (game_type_table) / sizeof (GameTypeTable))

typedef struct skill_level_table_t {
    int level;
    int trials;
} SkillLevelTable;

static SkillLevelTable skill_level_table[] = {
    { 0, 10 },
    { 1, 100 },
    { 2, 1000 }
};

#define SKILL_LEVEL_TABLE_SIZE (sizeof (skill_level_table) / sizeof (SkillLevelTable))

static const gchar *game_type_name (GameType type)
{
    gint ii = 0;
    for (ii = 0; ii < GAME_TYPE_TABLE_SIZE; ii++) {
        if (type == game_type_table[ii].type)
            return game_type_table[ii].name;
    }

    return NULL;
}

GameType game_type_from_string (const gchar *string)
{
    if (string) {
        gint ii =0;
        for (ii = 0; ii < GAME_TYPE_TABLE_SIZE; ii++)
            if (!strcmp (string, game_type_table[ii].name))
                return game_type_table[ii].type;
    }

    return GAME_YAHTZEE;
}

GameType get_new_game_type (void)
{
    return NewGameType;
}

void set_new_game_type (GameType type)
{
    NewGameType = type;
}

static void
WarnNumPlayersChanged (void)
{
  AdwDialog *dialog;

  dialog = adw_alert_dialog_new (_("Preferences will be updated"
                                   " in the next game."), NULL);
  adw_alert_dialog_add_response (ADW_ALERT_DIALOG (dialog), "ok", _("_OK"));
  adw_dialog_present (dialog, window);
}

static void
do_setup (AdwDialog * dialog, gpointer data)
{
  const gchar  *type_name = NULL;
  int i;
  guint skill_level;
  char **player_names;
  gsize n_player_names;

  NumberOfComputers = (int) adw_spin_row_get_value (ADW_SPIN_ROW (ComputerSpinner));
  NumberOfHumans = (int) adw_spin_row_get_value (ADW_SPIN_ROW (HumanSpinner));
  DoDelay = adw_switch_row_get_active (ADW_SWITCH_ROW (DelaySwitch));

  skill_level = adw_combo_row_get_selected (ADW_COMBO_ROW (SkillCombo));
  if (skill_level < SKILL_LEVEL_TABLE_SIZE)
    NUM_TRIALS = skill_level_table[skill_level].trials;

  NewGameType = adw_combo_row_get_selected (ADW_COMBO_ROW (GameTypeCombo));

  for (i = 0; i < MAX_NUMBER_OF_PLAYERS; i++) {
    if (players[i].name != _(DefaultPlayerNames[i]))
      g_free (players[i].name);
    players[i].name =
      g_strdup (gtk_editable_get_text (GTK_EDITABLE (PlayerNames[i])));

    if (i < NumberOfPlayers)
      score_list_set_column_title (ScoreList, i + 1, players[i].name);
  }

  setupdialog = NULL;

  n_player_names = MAX_NUMBER_OF_PLAYERS;
  player_names = g_newa (char *, n_player_names + 1);
  for (i = 0; i < MAX_NUMBER_OF_PLAYERS; ++i) {
    player_names[i] = players[i].name;
  }
  player_names[i] = NULL;

  g_settings_set_strv (settings, "player-names", (const gchar *const *) player_names);

  g_settings_set_int (settings, "number-of-computer-opponents", NumberOfComputers);

  g_settings_set_int (settings, "number-of-human-opponents", NumberOfHumans);

  g_settings_set_boolean (settings, "delay-between-rolls", DoDelay);

  type_name = game_type_name (NewGameType);
  if (type_name) {
    g_settings_set_string (settings, "game-type", type_name);
  }

  g_settings_set_int (settings, "monte-carlo-trials", NUM_TRIALS);

  if (((NumberOfComputers != OriginalNumberOfComputers)
       || (NumberOfHumans != OriginalNumberOfHumans)
       || (NewGameType != game_type))
      && !GameIsOver ())
    WarnNumPlayersChanged ();
}

/* Keeps the total number of players at or below the maximum */
static void
MaxPlayersCheck (GObject * object, GParamSpec * pspec, gpointer data)
{
  int numc, numh;

  numc = (int) adw_spin_row_get_value (ADW_SPIN_ROW (ComputerSpinner));
  numh = (int) adw_spin_row_get_value (ADW_SPIN_ROW (HumanSpinner));

  if ((numc + numh) > MAX_NUMBER_OF_PLAYERS) {
    if (object == G_OBJECT (HumanSpinner))
      adw_spin_row_set_value (ADW_SPIN_ROW (ComputerSpinner), MAX_NUMBER_OF_PLAYERS - numh);
    else
      adw_spin_row_set_value (ADW_SPIN_ROW (HumanSpinner), MAX_NUMBER_OF_PLAYERS - numc);
  }
}

void
setup_game (void)
{
  AdwPreferencesPage *page;
  AdwPreferencesGroup *group;
  GtkStringList *list;
  int skill_level;
  int i;

  if (setupdialog) {
    adw_dialog_present (ADW_DIALOG (setupdialog), window);
    return;
  }

  setupdialog = GTK_WIDGET (adw_preferences_dialog_new ());
  adw_dialog_set_title (ADW_DIALOG (setupdialog), _("Preferences"));
  adw_preferences_dialog_set_search_enabled (ADW_PREFERENCES_DIALOG (setupdialog), FALSE);
  g_signal_connect (setupdialog, "closed", G_CALLBACK (do_setup), NULL);

  page = ADW_PREFERENCES_PAGE (adw_preferences_page_new ());
  adw_preferences_dialog_add (ADW_PREFERENCES_DIALOG (setupdialog), page);

  /*--- Human players ---*/
  group = ADW_PREFERENCES_GROUP (adw_preferences_group_new ());
  adw_preferences_group_set_title (group, _("Human Players"));
  adw_preferences_page_add (page, group);

  OriginalNumberOfHumans = NumberOfHumans;
  HumanSpinner = adw_spin_row_new_with_range (1, MAX_NUMBER_OF_PLAYERS, 1);
  adw_preferences_row_set_title (ADW_PREFERENCES_ROW (HumanSpinner), _("_Number of players"));
  adw_preferences_row_set_use_underline (ADW_PREFERENCES_ROW (HumanSpinner), TRUE);
  adw_spin_row_set_value (ADW_SPIN_ROW (HumanSpinner), NumberOfHumans);
  g_signal_connect (HumanSpinner, "notify::value", G_CALLBACK (MaxPlayersCheck), NULL);
  adw_preferences_group_add (group, HumanSpinner);

  /*--- Computer opponents ---*/
  group = ADW_PREFERENCES_GROUP (adw_preferences_group_new ());
  adw_preferences_group_set_title (group, _("Computer Opponents"));
  adw_preferences_page_add (page, group);

  OriginalNumberOfComputers = NumberOfComputers;
  ComputerSpinner = adw_spin_row_new_with_range (0, MAX_NUMBER_OF_PLAYERS - 1, 1);
  adw_preferences_row_set_title (ADW_PREFERENCES_ROW (ComputerSpinner), _("N_umber of opponents"));
  adw_preferences_row_set_use_underline (ADW_PREFERENCES_ROW (ComputerSpinner), TRUE);
  adw_spin_row_set_value (ADW_SPIN_ROW (ComputerSpinner), NumberOfComputers);
  g_signal_connect (ComputerSpinner, "notify::value", G_CALLBACK (MaxPlayersCheck), NULL);
  adw_preferences_group_add (group, ComputerSpinner);

  list = gtk_string_list_new (NULL);
  gtk_string_list_append (list, C_("difficulty", "Easy"));
  gtk_string_list_append (list, C_("difficulty", "Medium"));
  gtk_string_list_append (list, C_("difficulty", "Hard"));
  SkillCombo = adw_combo_row_new ();
  adw_preferences_row_set_title (ADW_PREFERENCES_ROW (SkillCombo), _("_Difficulty"));
  adw_preferences_row_set_use_underline (ADW_PREFERENCES_ROW (SkillCombo), TRUE);
  adw_combo_row_set_model (ADW_COMBO_ROW (SkillCombo), G_LIST_MODEL (list));
  g_object_unref (list);
  skill_level = 0;
  while (NUM_TRIALS > skill_level_table[skill_level].trials &&
         skill_level < (SKILL_LEVEL_TABLE_SIZE - 1)) skill_level++;
  adw_combo_row_set_selected (ADW_COMBO_ROW (SkillCombo), skill_level);
  adw_preferences_group_add (group, SkillCombo);

  DelaySwitch = adw_switch_row_new ();
  adw_preferences_row_set_title (ADW_PREFERENCES_ROW (DelaySwitch), _("_Delay between rolls"));
  adw_preferences_row_set_use_underline (ADW_PREFERENCES_ROW (DelaySwitch), TRUE);
  adw_switch_row_set_active (ADW_SWITCH_ROW (DelaySwitch), DoDelay);
  adw_preferences_group_add (group, DelaySwitch);

  /*--- Game type (yahtzee or kismet style) ---*/
  group = ADW_PREFERENCES_GROUP (adw_preferences_group_new ());
  adw_preferences_page_add (page, group);

  list = gtk_string_list_new (NULL);
  gtk_string_list_append (list, C_("game type", "Regular"));
  gtk_string_list_append (list, C_("game type", "Colors"));
  GameTypeCombo = adw_combo_row_new ();
  adw_preferences_row_set_title (ADW_PREFERENCES_ROW (GameTypeCombo), _("Game Type"));
  adw_combo_row_set_model (ADW_COMBO_ROW (GameTypeCombo), G_LIST_MODEL (list));
  g_object_unref (list);
  NewGameType = game_type;
  adw_combo_row_set_selected (ADW_COMBO_ROW (GameTypeCombo), game_type);
  adw_preferences_group_add (group, GameTypeCombo);

  /*--- Player names ---*/
  group = ADW_PREFERENCES_GROUP (adw_preferences_group_new ());
  adw_preferences_group_set_title (group, _("Player Names"));
  adw_preferences_page_add (page, group);

  for (i = 0; i < MAX_NUMBER_OF_PLAYERS; i++) {
    gchar *title;

    PlayerNames[i] = adw_entry_row_new ();
    /* Translators: title of the entry for the name of a player in the preferences; %d is the number of the player */
    title = g_strdup_printf (_("Player %d"), i + 1);
    adw_preferences_row_set_title (ADW_PREFERENCES_ROW (PlayerNames[i]), title);
    g_free (title);
    gtk_editable_set_text (GTK_EDITABLE (PlayerNames[i]), players[i].name);
    adw_preferences_group_add (group, PlayerNames[i]);
  }

  adw_dialog_present (ADW_DIALOG (setupdialog), window);
}
