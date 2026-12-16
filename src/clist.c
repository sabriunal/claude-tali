/*
 * Gyatzee: Gnomified Yahtzee game.
 * (C) 1998 the Free Software Foundation
 *
 * File:   clist.c
 *
 * Author: Scott Heavner
 *
 *   Scoring is done using a GtkListBox and handled in this file.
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
#include <glib/gi18n.h>
#include <gtk/gtk.h>

#include <stdio.h>

#include "yahtzee.h"
#include "gyahtzee.h"

#define MAX_SCOREROWS (MAX_FIELDS + 5)
#define N_COLUMNS     (MAX_NUMBER_OF_PLAYERS + 1)

static gchar *row_tooltips[MAX_FIELDS];

static GtkWidget *list_box = NULL;
static GtkWidget *header_labels[N_COLUMNS];
static GtkSizeGroup *column_groups[N_COLUMNS];
static GtkWidget *rows[MAX_SCOREROWS];
static GtkWidget *cells[MAX_SCOREROWS][N_COLUMNS];
static gint n_rows = 0;

void
update_score_cell (GtkWidget * scorelist, gint row, gint col, int val)
{
  char *buf;

  g_return_if_fail (row >= 0 && row < n_rows);
  g_return_if_fail (col > 0 && col < N_COLUMNS);

  if (val < 0) {
    gtk_label_set_text (GTK_LABEL (cells[row][col]), "");
  } else {
    buf = g_strdup_printf ("%i", val);
    gtk_label_set_text (GTK_LABEL (cells[row][col]), buf);
    g_free (buf);
  }
}

/* Shows the active player by making the player name bold. */
void
ShowoffPlayer (GtkWidget * scorelist, int player, int so)
{
  GtkWidget *label;

  if (player < 0 || player >= MAX_NUMBER_OF_PLAYERS)
    return;

  label = header_labels[player + 1];
  if (label == NULL)
    return;

  if (so) {
    gtk_widget_add_css_class (label, "heading");
    gtk_widget_remove_css_class (label, "dim-label");
  } else {
    gtk_widget_remove_css_class (label, "heading");
    gtk_widget_add_css_class (label, "dim-label");
  }
}

/* Convert the row of the list into the score row */
static gint
score_row (gint row)
{
  if (row == R_UTOTAL || row == R_BONUS || row == R_BLANK1 ||
      row == R_GTOTAL || row == R_LTOTAL)
    return -1;

  /* Adjust for Upper Total / Bonus entries */
  if (row >= NUM_UPPER)
    row -= 3;

  if (row < 0 || row >= NUM_FIELDS)
    return -1;

  return row;
}

static void
row_activated_cb (GtkListBox * box, GtkListBoxRow * list_row,
		  gpointer user_data)
{
  int row = score_row (gtk_list_box_row_get_index (list_row));

  if (players[CurrentPlayer].comp)
    return;

  if (row >= 0) {
    if (row < NUM_FIELDS && !players[CurrentPlayer].finished) {
      if (play_score (CurrentPlayer, row) == SLOT_USED) {
        say (_("Already used! " "Where do you want to put that?"));
      } else {
        UndoScoreElement *elem = RedoHead ();
        if (elem && elem->player == CurrentPlayer) {
          RedoPlayer ();
        } else {
          NextPlayer ();
        }
      }
    }
  }
  update_undo_sensitivity ();
}

static GtkWidget *
create_cell (gint column, const gchar *text)
{
  GtkWidget *label = gtk_label_new (text);

  if (column == 0) {
    gtk_label_set_xalign (GTK_LABEL (label), 0.0);
    gtk_widget_set_hexpand (label, TRUE);
  } else {
    gtk_label_set_xalign (GTK_LABEL (label), 1.0);
    gtk_widget_set_size_request (label, 80, -1);
    gtk_label_set_ellipsize (GTK_LABEL (label), PANGO_ELLIPSIZE_END);
    gtk_label_set_width_chars (GTK_LABEL (label), 6);
    gtk_label_set_max_width_chars (GTK_LABEL (label), 10);
    gtk_widget_add_css_class (label, "numeric");
  }
  gtk_size_group_add_widget (column_groups[column], label);

  return label;
}

GtkWidget *
create_score_list (void)
{
  GtkWidget *box, *header, *scrolled;
  int i;

  box = gtk_box_new (GTK_ORIENTATION_VERTICAL, 6);

  for (i = 0; i < N_COLUMNS; i++)
    column_groups[i] = gtk_size_group_new (GTK_SIZE_GROUP_HORIZONTAL);

  header = gtk_box_new (GTK_ORIENTATION_HORIZONTAL, 12);
  gtk_widget_add_css_class (header, "score-header");
  for (i = 0; i < N_COLUMNS; i++) {
    header_labels[i] = create_cell (i, i == 0 ? "" : players[i - 1].name);
    if (i > 0)
      gtk_widget_add_css_class (header_labels[i], "dim-label");
    gtk_box_append (GTK_BOX (header), header_labels[i]);
  }
  gtk_box_append (GTK_BOX (box), header);

  list_box = gtk_list_box_new ();
  gtk_list_box_set_selection_mode (GTK_LIST_BOX (list_box), GTK_SELECTION_NONE);
  gtk_widget_add_css_class (list_box, "boxed-list");
  gtk_widget_add_css_class (list_box, "score-list");
  gtk_widget_set_valign (list_box, GTK_ALIGN_START);
  g_signal_connect (list_box, "row-activated",
		    G_CALLBACK (row_activated_cb), NULL);

  scrolled = gtk_scrolled_window_new ();
  gtk_scrolled_window_set_policy (GTK_SCROLLED_WINDOW (scrolled),
                                  GTK_POLICY_NEVER, GTK_POLICY_AUTOMATIC);
  gtk_scrolled_window_set_propagate_natural_height (GTK_SCROLLED_WINDOW (scrolled), TRUE);
  gtk_widget_set_vexpand (scrolled, TRUE);
  gtk_scrolled_window_set_child (GTK_SCROLLED_WINDOW (scrolled), list_box);
  gtk_box_append (GTK_BOX (box), scrolled);

  return box;
}

void
score_list_set_column_title (GtkWidget * scorelist, int column,
			     const char *str)
{
  g_return_if_fail (column > 0 && column < N_COLUMNS);

  gtk_label_set_text (GTK_LABEL (header_labels[column]), str);
}

static void
append_row (const gchar *title, gboolean total, gboolean spacer)
{
  GtkWidget *row, *hbox;
  gint i;

  g_return_if_fail (n_rows < MAX_SCOREROWS);

  row = gtk_list_box_row_new ();
  hbox = gtk_box_new (GTK_ORIENTATION_HORIZONTAL, 12);
  gtk_list_box_row_set_child (GTK_LIST_BOX_ROW (row), hbox);

  for (i = 0; i < N_COLUMNS; i++) {
    cells[n_rows][i] = create_cell (i, i == 0 ? title : "");
    gtk_widget_set_visible (cells[n_rows][i], i <= NumberOfPlayers);
    gtk_box_append (GTK_BOX (hbox), cells[n_rows][i]);
  }

  if (total)
    gtk_widget_add_css_class (row, "total");
  if (spacer) {
    gtk_widget_add_css_class (row, "spacer");
    gtk_widget_set_visible (hbox, FALSE);
  }
  if (total || spacer) {
    gtk_list_box_row_set_activatable (GTK_LIST_BOX_ROW (row), FALSE);
    gtk_widget_set_focusable (row, FALSE);
  }

  gtk_list_box_append (GTK_LIST_BOX (list_box), row);
  rows[n_rows++] = row;
}

void
setup_score_list (GtkWidget * scorelist)
{
  int i;

  g_return_if_fail (list_box != NULL);

  for (i = 0; i < n_rows; i++)
    for (int j = 0; j < N_COLUMNS; j++)
      gtk_size_group_remove_widget (column_groups[j], cells[i][j]);
  gtk_list_box_remove_all (GTK_LIST_BOX (list_box));
  n_rows = 0;

  for (i = 0; i < N_COLUMNS; i++) {
    if (i > 0)
      gtk_label_set_text (GTK_LABEL (header_labels[i]), players[i - 1].name);
    gtk_widget_set_visible (header_labels[i], i <= NumberOfPlayers);
  }

  for (i = 0; i < NUM_UPPER; i++)
    append_row (_(FieldLabels[i]), FALSE, FALSE);

  append_row (_(FieldLabels[F_BONUS]), TRUE, FALSE);
  append_row (_(FieldLabels[F_UPPERT]), TRUE, FALSE);
  append_row ("", FALSE, TRUE);

  for (i = 0; i < NUM_LOWER; i++)
    append_row (_(FieldLabels[i + NUM_UPPER]), FALSE, FALSE);

  append_row (_(FieldLabels[F_LOWERT]), TRUE, FALSE);
  append_row (_(FieldLabels[F_GRANDT]), TRUE, FALSE);
}

void
update_score_tooltips (void)
{
    gint ii;

    for (ii = 0; ii < NUM_FIELDS; ii++) {
        gint score = player_field_score (CurrentPlayer, ii);
        gint row = ii < NUM_UPPER ? ii : ii + 3;

        if (!row_tooltips[ii]) row_tooltips[ii] = g_new0 (gchar, 100);

        if (score >= 0)
            g_snprintf (row_tooltips[ii], 100, _("Score: %d"), score);
        else
            g_snprintf (row_tooltips[ii], 100, _("Field used"));

        if (row < n_rows)
            gtk_widget_set_tooltip_text (rows[row], row_tooltips[ii]);
    }
}
