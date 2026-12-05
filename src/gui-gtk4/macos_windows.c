/*
 * This file is part of Siril, an astronomy image processor.
 * Copyright (C) 2005-2011 Francois Meyer (dulle at free.fr)
 * Copyright (C) 2012-2026 team free-astro (see more in AUTHORS file)
 * Reference site is https://siril.org
 *
 * Siril is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * Siril is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with Siril. If not, see <http://www.gnu.org/licenses/>.
 */

#include "gui-gtk4/macos_windows.h"

#ifdef OS_OSX
/* Native window behaviour for every Siril window on macOS.
 *
 * Siril makes windows in three ways: the main window attached to the
 * GtkApplication, dialogs from GtkBuilder that are not attached to it, and
 * windows from gtk_window_new().  GtkApplication::window-added only fires for
 * the first kind, so watch gtk_window_get_toplevels() instead, which lists
 * every GtkWindow.
 *
 * For each window:
 *  - a GtkHeaderBar titlebar gets the native traffic lights (GTK >= 4.18);
 *    windows without a headerbar already get them from AppKit;
 *  - a window that cannot be resized is kept out of macOS full screen.
 *    AppKit marks every window FullScreenPrimary, so the green button and
 *    Fn+F would otherwise blow a fixed-size dialog up to the screen size;
 *  - a modal window cannot be minimized.  It is a child window of its parent,
 *    so Cmd+M would otherwise send it to the Dock while the parent keeps
 *    waiting for an answer. */

#include <gtk/gtk.h>
#include <gdk/macos/gdkmacos.h>
#include <AppKit/AppKit.h>

static void apply_window_policy(GtkWindow *window) {
	GdkSurface *surface = gtk_native_get_surface(GTK_NATIVE(window));
	if (!GDK_IS_MACOS_SURFACE(surface))
		return;
	NSWindow *nswindow = (NSWindow *) gdk_macos_surface_get_native_window(GDK_MACOS_SURFACE(surface));
	if (!nswindow)
		return;

	NSWindowCollectionBehavior behavior = [nswindow collectionBehavior];
	if (!gtk_window_get_resizable(window)) {
		behavior &= ~(NSWindowCollectionBehaviorFullScreenPrimary |
				NSWindowCollectionBehaviorFullScreenAuxiliary);
		behavior |= NSWindowCollectionBehaviorFullScreenNone;
	} else if (behavior & NSWindowCollectionBehaviorFullScreenNone) {
		behavior &= ~NSWindowCollectionBehaviorFullScreenNone;
		behavior |= NSWindowCollectionBehaviorFullScreenPrimary;
	}
	[nswindow setCollectionBehavior:behavior];

	/* GTK sets Miniaturizable only when it creates the NSWindow, so a
	 * change made here stays. */
	NSWindowStyleMask style = [nswindow styleMask];
	if (gtk_window_get_modal(window)) {
		if (style & NSWindowStyleMaskMiniaturizable)
			g_object_set_data(G_OBJECT(window), "siril-macos-unminiaturizable", GINT_TO_POINTER(1));
		style &= ~NSWindowStyleMaskMiniaturizable;
	} else if (g_object_steal_data(G_OBJECT(window), "siril-macos-unminiaturizable")) {
		style |= NSWindowStyleMaskMiniaturizable;
	}
	if (style != [nswindow styleMask])
		[nswindow setStyleMask:style];
}

static void use_native_controls(GtkWindow *window) {
#if GTK_CHECK_VERSION(4, 18, 0)
	GtkWidget *titlebar = gtk_window_get_titlebar(window);
	if (GTK_IS_HEADER_BAR(titlebar))
		gtk_header_bar_set_use_native_controls(GTK_HEADER_BAR(titlebar), TRUE);
#endif
}

static void on_window_realize(GtkWidget *widget, gpointer user_data) {
	(void) user_data;
	apply_window_policy(GTK_WINDOW(widget));
}

static void on_window_policy_changed(GObject *object, GParamSpec *pspec, gpointer user_data) {
	(void) pspec; (void) user_data;
	if (gtk_widget_get_realized(GTK_WIDGET(object)))
		apply_window_policy(GTK_WINDOW(object));
}

static void on_window_titlebar(GObject *object, GParamSpec *pspec, gpointer user_data) {
	(void) pspec; (void) user_data;
	use_native_controls(GTK_WINDOW(object));
}

static void setup_window(GtkWindow *window) {
	if (g_object_get_data(G_OBJECT(window), "siril-macos-window"))
		return;
	g_object_set_data(G_OBJECT(window), "siril-macos-window", GINT_TO_POINTER(1));

	use_native_controls(window);
	g_signal_connect(window, "notify::titlebar", G_CALLBACK(on_window_titlebar), NULL);
	g_signal_connect(window, "notify::resizable", G_CALLBACK(on_window_policy_changed), NULL);
	g_signal_connect(window, "notify::modal", G_CALLBACK(on_window_policy_changed), NULL);
	g_signal_connect(window, "realize", G_CALLBACK(on_window_realize), NULL);
	if (gtk_widget_get_realized(GTK_WIDGET(window)))
		apply_window_policy(window);
}

static void on_toplevels_changed(GListModel *toplevels, guint position, guint removed,
		guint added, gpointer user_data) {
	(void) removed; (void) user_data;
	for (guint i = position; i < position + added; i++) {
		GObject *item = g_list_model_get_item(toplevels, i);
		if (GTK_IS_WINDOW(item))
			setup_window(GTK_WINDOW(item));
		g_object_unref(item);
	}
}

void siril_macos_setup_all_windows(void) {
	GListModel *toplevels = gtk_window_get_toplevels();
	on_toplevels_changed(toplevels, 0, 0, g_list_model_get_n_items(toplevels), NULL);
	g_signal_connect(toplevels, "items-changed", G_CALLBACK(on_toplevels_changed), NULL);
}
#endif /* OS_OSX */
