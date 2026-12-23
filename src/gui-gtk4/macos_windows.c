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
 *  - while the main window is in full screen, dialogs open on top of it,
 *    see use_main_full_screen_space();
 *  - a modal window cannot be minimized, see miniaturize().  It is a child
 *    window of its parent, so Cmd+M would otherwise send it to the Dock while
 *    the parent keeps waiting for an answer;
 *  - a dialog stays in front of the main window while Siril is the active
 *    application, see update_window_level(). */

#include <gtk/gtk.h>
#include <gdk/macos/gdkmacos.h>
#include <AppKit/AppKit.h>
#include <objc/message.h>
#include <objc/runtime.h>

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

/* The native file panel is a sheet on its parent, not a GtkWindow, and AppKit
 * gives it the level of the parent.  On the main window it would then open
 * behind the raised dialogs.  A question from the panel, such as whether to
 * replace a file, is a sheet on the panel and opens at the normal level, so
 * raise it too.  setLevel: puts a sheet first in its level, so place it just
 * above its parent when Siril is no longer active, or it would cover the
 * application the user went to. */
static void update_sheet_levels(NSWindow *parent, gboolean active) {
	NSWindowLevel level = active ? NSModalPanelWindowLevel : NSNormalWindowLevel;
	for (NSWindow *sheet = [parent attachedSheet]; sheet; parent = sheet, sheet = [sheet attachedSheet]) {
		if ([sheet level] == level)
			continue;
		[sheet setLevel:level];
		if (!active && [sheet isVisible] && [parent isVisible])
			[sheet orderWindow:NSWindowAbove relativeTo:[parent windowNumber]];
	}
}

static char popup_key;

/* Popup menus, completion lists and tooltips are child windows and not
 * GtkWindows.  add_child_window() marks them.  GTK does not close them when the
 * user goes to another application, so lower them like the dialogs. */
static void update_popup_levels(NSWindow *parent, gboolean active) {
	NSWindowLevel level = active ? NSPopUpMenuWindowLevel : NSNormalWindowLevel;
	for (NSWindow *popup in [parent childWindows]) {
		if (!objc_getAssociatedObject(popup, &popup_key))
			continue;
		if ([popup level] != level) {
			[popup setLevel:level];
			if (!active && [popup isVisible] && [parent isVisible])
				[popup orderWindow:NSWindowAbove relativeTo:[parent windowNumber]];
		}
		update_popup_levels(popup, active);
	}
}

static void refresh_window_levels(gboolean active) {
	GListModel *toplevels = gtk_window_get_toplevels();
	for (guint i = 0; i < g_list_model_get_n_items(toplevels); i++) {
		GtkWindow *window = g_list_model_get_item(toplevels, i);
		update_window_level(window, active);
		update_sheet_levels(get_nswindow(window), active);
		update_popup_levels(get_nswindow(window), active);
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
				 * to.  When the main window is minimized there is nothing to place
				 * it above, so put it last.  A child window follows its parent.
				 * Minimized and closed windows are also in orderedWindows, and
				 * ordering them would show them again. */
				if (!active && ![nswindow parentWindow] && [nswindow isVisible]) {
					if ([main_nswindow isVisible])
						[nswindow orderWindow:NSWindowAbove relativeTo:[main_nswindow windowNumber]];
					else
						[nswindow orderBack:nil];
				}
			}
			g_object_unref(window);
		}
	}
	/* File panels, popups, and windows that are not on screen, such as minimized
	 * ones. */
	refresh_window_levels(active);
}

static gboolean is_full_screen(NSWindow *nswindow) {
	return nswindow && ([nswindow styleMask] & NSWindowStyleMaskFullScreen);
}

#define FULL_SCREEN_BEHAVIORS (NSWindowCollectionBehaviorFullScreenPrimary | \
		NSWindowCollectionBehaviorFullScreenAuxiliary | NSWindowCollectionBehaviorFullScreenNone | \
		NSWindowCollectionBehaviorMoveToActiveSpace)

/* While the active window is in full screen, macOS opens every window marked
 * FullScreenPrimary as a full-screen window of its own.  Mark a dialog as
 * auxiliary instead, so that it opens on top of the main window.  A dialog that
 * was shown before goes back to the Space it was last on, so a hidden one also
 * moves to the active Space when it is shown.  An open one must not, or it would
 * leave the main window when the user switches application, see on_shown(). */
static void use_main_full_screen_space(NSWindow *nswindow) {
	if (is_full_screen(nswindow))
		return;
	NSWindowCollectionBehavior behavior = [nswindow collectionBehavior] & ~FULL_SCREEN_BEHAVIORS;
	behavior |= NSWindowCollectionBehaviorFullScreenAuxiliary;
	if (![nswindow isVisible])
		behavior |= NSWindowCollectionBehaviorMoveToActiveSpace;
	[nswindow setCollectionBehavior:behavior];
}

/* GTK can show a window after "map", so wait for AppKit to report it. */
static void on_shown(NSWindow *nswindow) {
	NSWindowCollectionBehavior behavior = [nswindow collectionBehavior];
	if ([nswindow isKindOfClass:NSClassFromString(@"GdkMacosWindow")] && [nswindow isVisible] &&
			(behavior & NSWindowCollectionBehaviorMoveToActiveSpace))
		[nswindow setCollectionBehavior:behavior & ~NSWindowCollectionBehaviorMoveToActiveSpace];
}

/* GTK attaches a child window to its parent, which shows it, before "realize"
 * reaches on_window_realize().  Override this method in GTK's window class to
 * change the child before AppKit shows it.  The parent is the active window for
 * many questions, so it can be a dialog on top of the full-screen main window. */
static void add_child_window(id self, SEL cmd, NSWindow *child, NSWindowOrderingMode place) {
	gboolean full_screen = is_full_screen(self) ||
			(main_window && is_full_screen(get_nswindow(main_window)));
	if (full_screen && ([child collectionBehavior] & NSWindowCollectionBehaviorFullScreenPrimary))
		use_main_full_screen_space(child);
	NSWindowLevel level = [child level];
	struct objc_super super = { self, class_getSuperclass(NSClassFromString(@"GdkMacosWindow")) };
	((void (*)(struct objc_super *, SEL, NSWindow *, NSWindowOrderingMode)) objc_msgSendSuper)(&super,
			cmd, child, place);
	/* GTK makes popup menus and tooltips at NSPopUpMenuWindowLevel and then
	 * attaches them to their parent, and AppKit gives a child window the level
	 * of its parent.  A popup of the main window would then open behind the
	 * raised dialogs.  GTK also attaches a dialog again when it is maximized, and
	 * the file browser would then fall behind them.  Levels count across
	 * applications, so leave the level of the parent when Siril is not active. */
	if (level == NSPopUpMenuWindowLevel)
		objc_setAssociatedObject(child, &popup_key, @YES, OBJC_ASSOCIATION_RETAIN_NONATOMIC);
	if (objc_getAssociatedObject(child, &popup_key))
		level = NSPopUpMenuWindowLevel;
	if ([NSApp isActive] && [child level] < level)
		[child setLevel:level];
}

static char modal_key;

/* Keep a modal window out of the Dock.  Do not clear Miniaturizable in its style
 * mask instead: GTK shows a window without it again when no window has the
 * keyboard focus, and that brought a minimized parent back from the Dock. */
static void miniaturize(id self, SEL cmd, id sender) {
	if (objc_getAssociatedObject(self, &modal_key))
		return;
	struct objc_super super = { self, class_getSuperclass(NSClassFromString(@"GdkMacosWindow")) };
	((void (*)(struct objc_super *, SEL, id)) objc_msgSendSuper)(&super, cmd, sender);
}

static gboolean override_method(SEL selector, IMP method) {
	Class window_class = NSClassFromString(@"GdkMacosWindow");
	return window_class && class_addMethod(window_class, selector, method,
			method_getTypeEncoding(class_getInstanceMethod([NSWindow class], selector)));
}

static void override_window_methods(void) {
	if (!override_method(@selector(addChildWindow:ordered:), (IMP) add_child_window))
		g_warning("Dialogs may open as full-screen windows of their own");
	if (!override_method(@selector(miniaturize:), (IMP) miniaturize))
		g_warning("Modal dialogs can be minimized");
}

static void apply_full_screen_policy(GtkWindow *window) {
	NSWindow *nswindow = get_nswindow(window);
	if (!nswindow || is_full_screen(nswindow))
		return;

	NSWindowCollectionBehavior behavior = [nswindow collectionBehavior] & ~FULL_SCREEN_BEHAVIORS;
	behavior |= gtk_window_get_resizable(window) ? NSWindowCollectionBehaviorFullScreenPrimary :
			NSWindowCollectionBehaviorFullScreenNone;
	[nswindow setCollectionBehavior:behavior];

	if (stays_in_front(window) && main_window && is_full_screen(get_nswindow(main_window)))
		use_main_full_screen_space(nswindow);
}

static void refresh_full_screen_policy(gboolean hidden_only) {
	GListModel *toplevels = gtk_window_get_toplevels();
	for (guint i = 0; i < g_list_model_get_n_items(toplevels); i++) {
		GtkWindow *window = g_list_model_get_item(toplevels, i);
		if (!hidden_only || ![get_nswindow(window) isVisible])
			apply_full_screen_policy(window);
		g_object_unref(window);
	}
}

static void apply_window_policy(GtkWindow *window) {
	NSWindow *nswindow = get_nswindow(window);
	if (!nswindow)
		return;

	apply_full_screen_policy(window);

	gboolean modal = gtk_window_get_modal(window);
	/* GTK turns the button off for other windows with a parent, so change it only
	 * together with modal. */
	if (modal != (objc_getAssociatedObject(nswindow, &modal_key) != nil)) {
		objc_setAssociatedObject(nswindow, &modal_key, modal ? @YES : nil, OBJC_ASSOCIATION_RETAIN_NONATOMIC);
		[[nswindow standardWindowButton:NSWindowMiniaturizeButton] setEnabled:!modal];
	}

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
	apply_full_screen_policy(GTK_WINDOW(widget));
	update_window_level(GTK_WINDOW(widget), [NSApp isActive]);
}

static void on_window_unmap(GtkWidget *widget, gpointer user_data) {
	(void) user_data;
	apply_full_screen_policy(GTK_WINDOW(widget));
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
	g_signal_connect(window, "unmap", G_CALLBACK(on_window_unmap), NULL);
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

gboolean siril_macos_is_minimized(GtkWindow *window) {
	return window && gtk_widget_get_visible(GTK_WIDGET(window)) && [get_nswindow(window) isMiniaturized];
}

void siril_macos_setup_all_windows(GtkWindow *control_window) {
	main_window = control_window;
	override_window_methods();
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

	/* The sheet is not attached yet when this is sent. */
	[center addObserverForName:NSWindowWillBeginSheetNotification object:nil queue:nil
	                usingBlock:^(NSNotification *note) { (void) note; g_idle_add_once(refresh_window_levels_idle, NULL); }];

	[center addObserverForName:NSWindowDidChangeOcclusionStateNotification object:nil queue:nil
	                usingBlock:^(NSNotification *note) { on_shown([note object]); }];

	/* A dialog that is hidden when the main window enters full screen should open
	 * on top of it later.  One that is open stays where it is.  Dialogs can use
	 * full screen themselves again when the main window leaves it. */
	[center addObserverForName:NSWindowDidEnterFullScreenNotification object:nil queue:nil
	                usingBlock:^(NSNotification *note) { (void) note; refresh_full_screen_policy(TRUE); }];
	[center addObserverForName:NSWindowDidExitFullScreenNotification object:nil queue:nil
	                usingBlock:^(NSNotification *note) { (void) note; refresh_full_screen_policy(FALSE); }];

	GListModel *toplevels = gtk_window_get_toplevels();
	on_toplevels_changed(toplevels, 0, 0, g_list_model_get_n_items(toplevels), NULL);
	g_signal_connect(toplevels, "items-changed", G_CALLBACK(on_toplevels_changed), NULL);
}
#endif /* OS_OSX */
