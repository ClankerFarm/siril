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
 *    waiting for an answer;
 *  - a dialog stays in front of the main window while Siril is the active
 *    application, see update_window_level(). */

#include <gtk/gtk.h>
#include <gdk/macos/gdkmacos.h>
#include <AppKit/AppKit.h>

static GtkWindow *main_window = NULL;

static NSWindow *get_nswindow(GtkWindow *window) {
	GdkSurface *surface = gtk_native_get_surface(GTK_NATIVE(window));
	if (!GDK_IS_MACOS_SURFACE(surface))
		return nil;
	return (NSWindow *) gdk_macos_surface_get_native_window(GDK_MACOS_SURFACE(surface));
}

/* Dialogs opened by siril_open_dialog() are marked; other dialogs are known by
 * their parent.  Modal windows are included: GTK raises them, but AppKit gives
 * a child window the level of its parent again, which would leave a question
 * hidden behind the raised dialogs while it blocks them. */
static gboolean stays_in_front(GtkWindow *window) {
	return gtk_window_get_modal(window) || gtk_window_get_transient_for(window) ||
			g_object_get_data(G_OBJECT(window), "siril-macos-in-front");
}

/* A dialog that is not a child window falls behind the main window on a click
 * in the image.  Raise its level instead of making it a child window, so that
 * it can still be minimized, tiled and moved on its own.  The level counts
 * across applications, so use it only while Siril is active. */
static void update_window_level(GtkWindow *window, gboolean active) {
	NSWindow *nswindow = get_nswindow(window);
	if (!nswindow || !stays_in_front(window))
		return;

	/* AppKit leaves a raised window out of window cycling and Mission Control
	 * unless told otherwise. */
	[nswindow setCollectionBehavior:[nswindow collectionBehavior] |
			NSWindowCollectionBehaviorManaged | NSWindowCollectionBehaviorParticipatesInCycle];

	NSWindowLevel level = NSNormalWindowLevel;
	if (active) {
		GtkWindow *parent = gtk_window_get_transient_for(window);
		level = NSFloatingWindowLevel;
		if (gtk_window_get_modal(window) || (parent && gtk_window_get_modal(parent)))
			level = NSModalPanelWindowLevel;
		else if (parent)
			/* AppKit puts a child window last in its level, also when it is
			 * ordered front.  Such a window can wait for an answer without
			 * being modal, like the file browser, so keep it above the other
			 * dialogs. */
			level = NSFloatingWindowLevel + 1;
	}
	if ([nswindow level] != level)
		[nswindow setLevel:level];
}

static void refresh_window_levels(gboolean active) {
	GListModel *toplevels = gtk_window_get_toplevels();
	for (guint i = 0; i < g_list_model_get_n_items(toplevels); i++) {
		GtkWindow *window = g_list_model_get_item(toplevels, i);
		update_window_level(window, active);
		g_object_unref(window);
	}
}

static void refresh_window_levels_idle(gpointer user_data) {
	(void) user_data;
	refresh_window_levels([NSApp isActive]);
}

static void update_all_window_levels(gboolean active) {
	GListModel *toplevels = gtk_window_get_toplevels();
	NSWindow *main_nswindow = main_window ? get_nswindow(main_window) : nil;
	NSArray<NSWindow *> *front_to_back = [NSApp orderedWindows];

	/* setLevel: puts the window first in its new level, so raise from the
	 * back to keep the order. */
	NSEnumerator<NSWindow *> *order = active ? [front_to_back reverseObjectEnumerator] :
			[front_to_back objectEnumerator];
	for (NSWindow *nswindow in order) {
		for (guint i = 0; i < g_list_model_get_n_items(toplevels); i++) {
			GtkWindow *window = g_list_model_get_item(toplevels, i);
			if (get_nswindow(window) == nswindow && stays_in_front(window)) {
				update_window_level(window, active);
				/* When lowering, place the window just above the main window, or
				 * it may end up behind it or over the application the user went
				 * to.  A child window follows its parent.  A minimized window is
				 * also in orderedWindows, and ordering it would bring it back from
				 * the Dock. */
				if (!active && ![nswindow parentWindow] && ![nswindow isMiniaturized] &&
						[main_nswindow isVisible])
					[nswindow orderWindow:NSWindowAbove relativeTo:[main_nswindow windowNumber]];
			}
			g_object_unref(window);
		}
	}
	/* Windows that are not on screen, such as minimized ones. */
	refresh_window_levels(active);
}

static void apply_window_policy(GtkWindow *window) {
	NSWindow *nswindow = get_nswindow(window);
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

	update_window_level(window, [NSApp isActive]);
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

static void on_window_map(GtkWidget *widget, gpointer user_data) {
	(void) user_data;
	update_window_level(GTK_WINDOW(widget), [NSApp isActive]);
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
	/* GTK resets the level when the parent changes. */
	g_signal_connect(window, "notify::transient-for", G_CALLBACK(on_window_policy_changed), NULL);
	g_signal_connect(window, "realize", G_CALLBACK(on_window_realize), NULL);
	g_signal_connect(window, "map", G_CALLBACK(on_window_map), NULL);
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

void siril_macos_keep_in_front(GtkWindow *window) {
	g_object_set_data(G_OBJECT(window), "siril-macos-in-front", GINT_TO_POINTER(1));
	update_window_level(window, [NSApp isActive]);
}

void siril_macos_setup_all_windows(GtkWindow *control_window) {
	main_window = control_window;
	NSNotificationCenter *center = [NSNotificationCenter defaultCenter];
	[center addObserverForName:NSApplicationDidBecomeActiveNotification object:nil queue:nil
	                usingBlock:^(NSNotification *note) { (void) note; update_all_window_levels(TRUE); }];
	[center addObserverForName:NSApplicationDidResignActiveNotification object:nil queue:nil
	                usingBlock:^(NSNotification *note) { (void) note; update_all_window_levels(FALSE); }];
	/* GTK attaches the child windows again when a window becomes the main window,
	 * and AppKit then gives them the level of their parent.  Wait until GTK is
	 * done before setting the levels. */
	[center addObserverForName:NSWindowDidBecomeMainNotification object:nil queue:nil
	                usingBlock:^(NSNotification *note) { (void) note; g_idle_add_once(refresh_window_levels_idle, NULL); }];
	/* GTK detaches a child window while it is minimized, which resets its level,
	 * and attaches it again when it comes back. */
	[center addObserverForName:NSWindowDidDeminiaturizeNotification object:nil queue:nil
	                usingBlock:^(NSNotification *note) { (void) note; g_idle_add_once(refresh_window_levels_idle, NULL); }];

	GListModel *toplevels = gtk_window_get_toplevels();
	on_toplevels_changed(toplevels, 0, 0, g_list_model_get_n_items(toplevels), NULL);
	g_signal_connect(toplevels, "items-changed", G_CALLBACK(on_toplevels_changed), NULL);
}
#endif /* OS_OSX */
