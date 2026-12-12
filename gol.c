//United States V.S. Russia
//                    &
//                   France

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>
#include <signal.h>
#include <sys/ioctl.h>
#include <termios.h>
#include <math.h>
#include <stdbool.h>
#include <gtk/gtk.h>

#ifdef _WIN32
#include <windows.h>
#define sleep(ms) Sleep(ms)
#else
#include <unistd.h>
#define sleep(ms) usleep((ms) * 1000)
#endif

#define GRID_SIZE 25
#define WINDOW_SIZE 800

typedef struct {
    int grid[GRID_SIZE][GRID_SIZE];
    int cell_size;
    GtkWidget *drawing_area;
} AppState;



static void draw_cb2(GtkDrawingArea *drawing_area, cairo_t *cr, int width, int height, gpointer user_data) {
    AppState *state = (AppState *)user_data;
}

// Draw
static void draw_cb(GtkDrawingArea *drawing_area, cairo_t *cr, int width, int height, gpointer user_data) {
    AppState *state = (AppState *)user_data;


    // bg
    cairo_set_source_rgb(cr, 0.95, 0.95, 0.95);
    cairo_paint(cr);


    // Draw 2 electric boogaloo
    for (int row = 0; row < GRID_SIZE; row++) {
        for (int col = 0; col < GRID_SIZE; col++) {
            int x = col * state->cell_size;
            int y = row * state->cell_size;


            if (state->grid[row][col]) {
                cairo_set_source_rgb(cr, 0.1, 0.3, 0.6);
            } else {
                cairo_set_source_rgb(cr, 0.8, 0.8, 0.8);
            }


            // Draw 3 electric beegalee
            cairo_rectangle(cr, x, y, state->cell_size - 1, state->cell_size - 1);
            cairo_fill(cr);
        }
    }
}


static void on_click_pressed(GtkGestureClick *gesture, int n_press, double x, double y, gpointer user_data) {
    GtkWidget *drawing_area = GTK_WIDGET(gtk_event_controller_get_widget(GTK_EVENT_CONTROLLER(gesture)));
    AppState *state = (AppState *)user_data;


    int col = (int)(x / state->cell_size);
    int row = (int)(y / state->cell_size);


    if (col >= 0 && col < GRID_SIZE && row >= 0 && row < GRID_SIZE) {
        state->grid[row][col] = !state->grid[row][col];
        
        gtk_widget_queue_draw(drawing_area);
    }
}

static void step(AppState *state) {
    int next_grid[GRID_SIZE][GRID_SIZE] = {0};

    for (int row = 0; row < GRID_SIZE; row++) {
        for (int col = 0; col < GRID_SIZE; col++) {
            
            int alive_neighbors = 0;
            
            for (int dr = -1; dr <= 1; dr++) {
                for (int dc = -1; dc <= 1; dc++) {
                    if (dr == 0 && dc == 0) continue;
                    
                    int nr = row + dr;
                    int nc = col + dc;
                    
                    if (nr >= 0 && nr < GRID_SIZE && nc >= 0 && nc < GRID_SIZE) {
                        alive_neighbors += state->grid[nr][nc];
                    }
                }
            }

            if (state->grid[row][col] == 1) { 
                if (alive_neighbors == 2 || alive_neighbors == 3) {
                    next_grid[row][col] = 1; 
                } else {
                    next_grid[row][col] = 0; 
                }
            } else { 
                if (alive_neighbors == 3) {
                    next_grid[row][col] = 1; 
                }
            }
        }
    }

    memcpy(state->grid, next_grid, sizeof(state->grid));
    
    if (state->drawing_area) {
        gtk_widget_queue_draw(state->drawing_area);
    }
}

static void on_button_clicked(GtkButton *button, gpointer user_data) {
    AppState *state = (AppState *)user_data;
    const char *label = gtk_button_get_label(button);
    if (strcmp(label, "Clear") == 0) {
        memset(state->grid, 0, sizeof(state->grid));
        
        gtk_widget_queue_draw(state->drawing_area);
    }
    if (strcmp(label, "Step") == 0) {
        step(state);
    }
}

static void activate(GtkApplication *app, gpointer user_data) {
    AppState *state = g_new0(AppState, 1);
    state->cell_size = WINDOW_SIZE / GRID_SIZE;

    GtkWidget *box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 5);

    // window
    GtkWidget *window = gtk_application_window_new(app);
    gtk_window_set_title(GTK_WINDOW(window), "gol");
    gtk_window_set_default_size(GTK_WINDOW(window), WINDOW_SIZE, WINDOW_SIZE);

    GtkWidget *window2 = gtk_application_window_new(app);
    gtk_window_set_title(GTK_WINDOW(window2), "Controls");
    gtk_window_set_default_size(GTK_WINDOW(window2), 700, 500);

    // drawing area
    GtkWidget *drawing_area = gtk_drawing_area_new();
    state->drawing_area = drawing_area;
    gtk_widget_set_size_request(drawing_area, WINDOW_SIZE, WINDOW_SIZE);
    gtk_drawing_area_set_draw_func(GTK_DRAWING_AREA(drawing_area), draw_cb, state, NULL);

    GtkWidget *button1 = gtk_button_new_with_label("Clear");
    GtkWidget *button2 = gtk_button_new_with_label("Step");
    GtkWidget *button3 = gtk_button_new_with_label(":3");

    // Connect the buttons to the click function
    g_signal_connect(button1, "clicked", G_CALLBACK(on_button_clicked), state);
    g_signal_connect(button2, "clicked", G_CALLBACK(on_button_clicked), state);
    g_signal_connect(button3, "clicked", G_CALLBACK(on_button_clicked), state);


    // click gesture controller
    GtkGesture *click = gtk_gesture_click_new();
    gtk_gesture_single_set_button(GTK_GESTURE_SINGLE(click), GDK_BUTTON_PRIMARY);
    g_signal_connect(click, "pressed", G_CALLBACK(on_click_pressed), state);
    gtk_widget_add_controller(drawing_area, GTK_EVENT_CONTROLLER(click));

    gtk_box_append(GTK_BOX(box), button1);
    gtk_box_append(GTK_BOX(box), button2);
    gtk_box_append(GTK_BOX(box), button3);

    
    gtk_window_set_child(GTK_WINDOW(window), drawing_area);
    gtk_window_set_child(GTK_WINDOW(window2), box);
    gtk_window_present(GTK_WINDOW(window));
    gtk_window_present(GTK_WINDOW(window2));

}


int main(int argc, char **argv) {
    GtkApplication *app = gtk_application_new("rwp.gol", G_APPLICATION_DEFAULT_FLAGS);
    g_signal_connect(app, "activate", G_CALLBACK(activate), NULL);
    int status = g_application_run(G_APPLICATION(app), argc, argv);
    g_object_unref(app);
    return status;
}