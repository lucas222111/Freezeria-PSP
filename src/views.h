#include "menu.h"
static void helpView(void) {
    menuBG();
    title(240, 7, 2, "How to play");
    blit(ITEM_CARD, 12, 37, 456, 199, 0);
    rect(26, 49, 429, 174, WHITE);
    const char *lines[] = {"X takes the next order. Read the ticket from the bottom up.",
                           "Match cup, mix-in and syrup. Press X in the green for each pour.",
                           "Start a blender with X. Press X at the green mark to stop it.",
                           "Pick with Up/Down. Hold X and sweep left and right to fill all bars.",
                           "Place garnishes with X. Press Select after each row, then X to serve.",
                           "L/R changes stations. Tap Square to cycle or hold to pick an order.",
                           "Triangle restarts a cup. Start pauses. Progress saves after each day."};
    for (int i = 0; i < 7; i++) {
        pill(24, 54 + i * 25, 19, 19, 9, colors[min(i, 3)]);
        mid(33, 55 + i * 25, 0, WHITE, fmt("%d", i + 1));
        text(49, 55 + i * 25, width(0, lines[i]) > 406 ? 3 : 0, INK, lines[i]);
    }
    bottomHint(helpReturn == HUB ? "Square  Replay training       X  Back" : "X  Got it");
}
#include "coach.h"
static void orderBoard(void) {
    menuBG();
    int count = taken - served, rows = count > 4 ? 2 : 1;
    title(240, 3, 1, "Open orders");
    if (arrived > taken)
        mid(410, 9, 3, GOLD, fmt("%d in line", arrived - taken));
    for (int i = 0; i < count; i++) {
        int id = openTicket(i);
        Ticket *t = jobs + id;
        int cols = min(count, 4), x = 240 + (2 * (i % 4) + 1 - cols) * 58;
        int lift = max(0, 7 + i / 2 - (boardAge - BOARD_DELAY));
        int y = (rows == 1 ? 88 : 37) + (i / 4) * 102 - lift * lift / 3;
        int highlight = i == boardIndex, ready = inBlendZone(t);
        Color c = t->burned ? RED : ready ? GREEN : colors[destStation(t)];
        if (highlight)
            y -= 3;
        pill(x - 56, y - 2, 112, 98, 9, highlight ? GOLD : RGB(83, 79, 81));
        pill(x - 53, y + 1, 106, 92, 7, CREAMBG);
        pill(x - 51, y + 3, 102, 18, 5, WHITE);
        text(x - 48, y + 4, 3, RED, fmt("%02d", id + 1));
        const char *name = t->order.name;
        if (width(3, name) > 78)
            name = fmt("%.10s", name);
        mid(x + 10, y + 4, 3, INK, name);
        idle(t->id, x - 26, y + 73, 50);
        scaled(MIXIN + t->order.mix, x + 10, y + 34, 21, 21);
        scaled(SYRUP + t->order.syrup, x + 34, y + 34, 21, 21);
        int seconds = t->wait / 30;
        mid(x + 21, y + 46, 3, INK, fmt("%d:%02d", seconds / 60, seconds % 60));
        if (t->phase == MIXING) {
            int goal = target[t->order.blend];
            rect(x - 2, y + 64, 47, 6, INK);
            rect(x - 1, y + 65, min(45, t->blend * 45 / goal), 4, c);
        }
        pill(x - 51, y + 74, 102, 17, 5, c);
        const char *status = t->phase == SERVE   ? "Serve"
                             : t->phase == PLACE ? "Garnish"
                             : t->phase == MIXING
                                 ? fmt("Mix %d  %s", t->mixer + 1,
                                       t->burned                           ? "HOT"
                                       : ready                             ? "STOP!"
                                       : t->blend > target[t->order.blend] ? "Late"
                                                                           : blends[t->order.blend])
                             : t->phase == READY ? "Start mixer"
                                                 : stations[destStation(t)];
        title(x, y + 74, 3, status);
        if (highlight)
            focusMark(x, y - 9 - wave(9) / 4);
    }
    bottomHint("D-pad  Choose    Release Square  Go    Circle  Cancel");
}
static void render(void) {
    if (state == TRASH || state == ERASE) {
        background(BEACH, 0, 0);
        shade();
    }
    switch (state) {
    case TITLE:
        titleView();
        break;
    case FILES:
        fileView();
        break;
    case CHOOSE:
        fileView();
        break;
    case RECORDS:
        menuBG();
        title(240, 18, 2, "High scores");
        for (int i = 0; i < 3; i++) {
            int x = 88 + i * 152;
            draw(PARCHMENT, x - 60, 48);
            mid(x, 62, 1, INK, fmt("File %d", i + 1));
            mid(x, 95, 0, INK, saves[i].day ? workerName(saves[i].worker) : "Empty");
            mid(x, 125, 1, RED, fmt("%d pts", saves[i].points));
            mid(x, 155, 0, INK, fmt("Best day   %d%%", saves[i].best));
            mid(x, 188, 0, GREEN, cash(saves[i].earned));
        }
        bottomHint("Circle   Back");
        break;
    case CREDITS:
        menuBG();
        center(LOGO, 240, 62);
        center(FLIP, 240, 141);
        mid(240, 175, 1, WHITE, "Original game by Flipline Studios");
        mid(240, 199, 0, WHITE, "Unofficial PSP homebrew adaptation");
        bottomHint("Circle   Back");
        break;
    case STORY:
        storyFrame(story, save.worker);
        rect(348, 240, 85, 32, RGB(0, 0, 0));
        label(417, 246, 115, "Start  Skip");
        break;
    case HUB:
        rankCards(0);
        break;
    case BOOK:
        bookView();
        break;
    case TALK:
        conversation();
        break;
    case REVEAL:
    case AWARDS:
    case PAYCHECK:
        unlockView();
        break;
    case EDITOR:
        editorView();
        break;
    case INVENTORY:
        inventoryView();
        break;
    case BADGES:
        badgeView();
        break;
    case SHOP:
        shopView();
        break;
    case HELP:
        helpView();
        break;
    case OPENING:
        dayOpening();
        break;
    case PLAY:
        if (boardOpen())
            orderBoard();
        else
            playView();
        break;
    case REPORT:
        reportView();
        break;
    case RESULT:
    case SUMMARY:
        if (state == SUMMARY)
            rankCards(1);
        else
            giveOrder();
        break;
    case PAUSE: {
        const char *options[] = {"Resume", "How to play", muted ? "Sound off" : "Sound on",
                                 "Restart day", "Leave day"};
        menuBG();
        center(PAUSECARD, 240, 28);
        for (int i = 0; i < 5; i++)
            green(240, 67 + 36 * i, 192, options[i], menu == i);
        bottomHint("X  Select      Start  Resume");
        break;
    }
    case CONFIRM_DAY: {
        menuBG();
        center(BLACK_CARD, 240, 133);
        title(240, 52, 2, prevMenu == 3 ? "Restart day?" : "Leave day?");
        mid(240, 92, 1, GOLD, practice ? "Practice" : fmt("Day %d", save.day));
        mid(240, 119, 0, WHITE, fmt("%d / %d served     %s tips", served, total, cash(dayTips)));
        mid(240, 145, 0, WHITE, practice ? "Your save is safe." : "Today's progress will be lost.");
        bottomHint(prevMenu == 3 ? "Select  Restart day     Circle  Cancel"
                                 : "Select  Leave day     Circle  Cancel");
        break;
    }
    case TRASH:
    case ERASE:
        center(BLACK_CARD, 240, 136);
        mid(240, 103, 1, WHITE, state == ERASE ? "Erase this file?" : "Throw out this cup?");
        center(state == ERASE ? ERASE_GAME : YES, 172, 145);
        center(CANCEL_GAME, 310, 145);
        mid(240, 167, 0, WHITE,
            state == ERASE ? "Select  Erase permanently      Circle  Cancel"
                           : "X  Restart cup      Circle  Cancel");
        break;
    }
    if (toastTime) {
        int w = width(0, message) + 26;

        pill(237 - w / 2, 0, w + 6, 29, 9, INK);
        pill(240 - w / 2, 3, w, 23, 6, GOLD);
        mid(240, 7, 0, INK, message);
    }
    if (lessonId())
        drawLesson();
    if (saveError && state != FILES && state != TITLE)
        label(240, 217, 288, "Save failed. Check Memory Stick.");
}
