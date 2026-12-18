//  text_input.cpp
//
//  Created by Rob Ross on 12/17/26.
//
//  Copyright (c) 2026.  All rights reserved.


#include "text_input.h"

#include "colors.h"
#include "keys.h"

namespace mazes_n_things {
// -----------------------------------------------------------------
//   Text Line Input View
// -----------------------------------------------------------------

void update_text_input_scroll_offset(TextLineInputModel &model, const int visible_width) {
    if (visible_width <= 0) return;

    // Scroll left if cursor moves before the visible window
    if (model.pos < model.scroll_offset) {
        model.scroll_offset = model.pos;
    }
    // Scroll right if cursor moves beyond the visible window
    else if (model.pos >= model.scroll_offset + visible_width) {
        model.scroll_offset = model.pos - visible_width + 1;
    }

    // Guard against negative offsets or overshooting
    if (model.scroll_offset < 0) {
        model.scroll_offset = 0;
    }
}

void TextLineInputView::draw(const WidgetContext &context, const TextLineInputModel &model) {
    WindowPtr win = context.win;
    WINDOW *win_ptr = context.win.get();
    werase(win_ptr);
    int visible_width = getmaxx(win_ptr);
    log_printlnf("window bounds: %s,  visible_width=%d", window_bounds(win_ptr).toString().c_str(), visible_width);

    // todo this update smells like it belongs in the controller, not the view
    update_text_input_scroll_offset(const_cast<TextLineInputModel &>(model), visible_width);
    // Render only the slice of text fitting inside the viewport
    mvwprintw(win_ptr, 0, 0, "%.*ls", visible_width, &model.buffer[model.scroll_offset]);

    if (context.is_focused) {
        // curs_set(1);
        //apply highlight to the selection, if any
        int sel_start = model.selection.start - model.scroll_offset;
        int sel_size = model.selection.end - model.selection.start;

        if (sel_size > 0 && sel_start < visible_width && sel_start + sel_size > 0) {
            if (sel_start < 0) {
                sel_size += sel_start;
                sel_start = 0;
            }

            if (sel_start + sel_size > visible_width) {
                sel_size = visible_width - sel_start;
            }
            attr_t attrs;
            short pair;
            wattr_get(win_ptr, &attrs, &pair, nullptr); // get existing
            mvwchgat(win_ptr, 0, sel_start, sel_size,
                     A_REVERSE, pair, nullptr);
        }
    }

    // Position cursor relative to screen coordinates
    int scrolled_pos = model.pos - model.scroll_offset;
    log_printlnf("model.pos=%d, scroll_offset=%d", model.pos, model.scroll_offset);

    int result = wmove(win_ptr, 0, scrolled_pos);
    log_printlnf("Moving cursor to r:%d, c:%d, result=%d", 0, scrolled_pos, result);

    // todo temp debug
    result = wmove(win_ptr, 50, 50);
    log_printlnf("Moving cursor to r:%d, c:%d, result=%d", 50, 50, result);

    wnoutrefresh(win_ptr);

    log_printlnf("win:y:%d, x:%d, model.pos:%d, model.scroll_offset:%d, scrolled pos:%d, "
                 "sel x:%d, y:%d, a:%d",
                 getcury(win_ptr), getcurx(win_ptr),
                 model.pos, model.scroll_offset, scrolled_pos,
                 model.selection.start, model.selection.end, model.selection_anchor);
}


// -----------------------------------------------------------------
//   Text Line Input Controller
// -----------------------------------------------------------------

void reset_selection_state(TextLineInputModel &model) {
    model.selection.start = -1;
    model.selection.end = -1;
    model.selection_anchor = -1;
}

static void update_selection(TextLineInputModel &model, int new_pos) {
    if (model.selection_anchor < 0) {
        model.selection_anchor = model.pos;
    }

    model.pos = new_pos;

    model.selection.start = model.selection_anchor < model.pos
                                ? model.selection_anchor
                                : model.pos;
    model.selection.end = model.selection_anchor > model.pos
                              ? model.selection_anchor
                              : model.pos;

    if (model.selection.start == model.selection.end) {
        reset_selection_state(model);
    }
}

// Copy current selection to internal kill_ring buffer and System clipboard
int copy_selection(TextLineInputModel &model) {
    if (model.selection.start == -1) return 0;

    int copy_len = model.selection.end - model.selection.start;
    if (copy_len > 0) {
        wmemcpy(model.kill_ring, &model.buffer[model.selection.start], copy_len);
        model.kill_ring[copy_len] = L'\0';
        model.kill_size = copy_len;
        // Synchronize with OS clipboard
        copy_to_system_clipboard(model.kill_ring, copy_len);
    }
    return copy_len;
}

// remove the current selection from the state buffer and move the remaining characters up
int delete_selection(TextLineInputModel &model) {
    if (model.selection.start == -1) return 0;
    int cut_len = model.selection.end - model.selection.start;
    if (cut_len > 0) {
        wmemmove(&model.buffer[model.selection.start],
                 &model.buffer[model.selection.end],
                 model.size - model.selection.start + 1);
        model.size -= cut_len;
    }
    return cut_len;
}

bool TextLineInputController::handle_key(
    const WidgetContext &context,
    TextLineInputModel &model,
    TextLineInputView &view,
    const EventInfo &key_event) {
    // todo we need two switches discriminated by key_event.kind, ie. CHARACTER vs KEY_CODE
    if ((key_event.kind == EventInfo::CHARACTER and key_event.is_ctrl) or
        key_event.kind == EventInfo::KEYCODE) {
        // non-printable control, function, accelerator shortcuts, editor meta commands
        int key = key_event.kind == EventInfo::CHARACTER ? key_event.character : key_event.key_code;
        switch (key) {
            // jump to beginning of line
            case KEY_CTRL_A:
            case KEY_CTRL_ALT_LEFT:
            case KEY_HOME: {
                model.pos = 0;
                reset_selection_state(model);
                break;
            }

            // jump to end of line
            case KEY_CTRL_E:
            case KEY_END: {
                model.pos = model.size;
                reset_selection_state(model);
                break;
            }

            // back one char
            case KEY_CTRL_B:
            case KEY_LEFT: {
                if (model.pos > 0) model.pos--;
                reset_selection_state(model);
                break;
            }

            // Shift-Left arrow : add the previous character to current selection
            case KEY_SLEFT: {
                log_printf("\nGot KEY_SLEFT. pos:%d, sel: [%d, %d)\n", model.pos, model.selection.start,
                           model.selection.end);

                if (model.pos > 0) {
                    update_selection(model, model.pos - 1);
                }

                // if ( model.pos > 0 ) {
                //     if (model.selection.end == -1 ) {
                //         // start of new selection
                //         model.selection.end = model.pos;
                //         model.selection.start = --model.pos;
                //     }  else if (model.pos > model.selection.start) {
                //         //shrinking an existing selection
                //         model.selection.end = --model.pos;
                //     }else {
                //         // expanding an existing selection
                //         model.selection.start = --model.pos;
                //     }
                // }

                log_printf("\nAfter KEY_SLEFT. pos:%d, sel: [%d, %d)\n", model.pos, model.selection.start,
                           model.selection.end);

                break;
            }

            // forward one character
            case KEY_CTRL_F:
            case KEY_RIGHT: {
                if (model.pos < model.size) model.pos++;
                reset_selection_state(model);
                break;
            }

            // Shift-Right arrow: add next character to current selection
            case KEY_SRIGHT: {
                log_printf("\nGot KEY_SRIGHT. pos:%d, sel: [%d, %d)\n", model.pos, model.selection.start,
                           model.selection.end);

                if (model.pos < model.size) {
                    update_selection(model, model.pos + 1);
                }

                // if (model.pos < model.size) {
                //     if (model.selection.end == -1 ) {
                //         // start of new selection
                //         model.selection.start = model.pos;
                //         model.selection.end = ++model.pos;
                //     } else if (model.pos < model.selection.end ) {
                //         //shrinking an existing selection
                //         model.selection.start = ++model.pos;
                //     } else {
                //         // expanding an existing selection
                //         model.selection.end = ++model.pos;
                //     }
                // }


                log_printf("\nAfter KEY_SRIGHT. pos:%d, sel: [%d, %d)\n", model.pos, model.selection.start,
                           model.selection.end);
                break;
            }

            // back one word
            case KEY_ALT_B: {
                reset_selection_state(model);
                if (model.pos == 0) {
                    break; // Already at the start; no model. transition needed
                }

                // Begin inspection strictly to the left of the cursor
                int i = model.pos - 1;
                // 1. Skip whitespace immediately to the left
                while (i >= 0 && iswspace(model.buffer[i])) {
                    i--;
                }

                // 2. Consume word characters to find the word boundary
                while (i >= 0 && !iswspace(model.buffer[i])) {
                    i--;
                }

                // 3. Position the cursor at the first character of the word
                model.pos = i + 1;
                break;
            }

            // add the previous word to current selection
            case KEY_SHIFT_ALT_B: {
                if (model.pos == 0) {
                    break;
                }

                // int anchor = model.pos;
                // if (model.selection.end != -1) {
                //     anchor = model.pos == model.selection.start
                //         ? model.selection.end
                //         : model.selection.start;
                // }

                // Begin inspection strictly to the left of the cursor
                int i = model.pos - 1;
                // 1. Skip whitespace immediately to the left
                while (i >= 0 && iswspace(model.buffer[i])) {
                    i--;
                }

                // 2. Consume word characters to find the word boundary
                while (i >= 0 && !iswspace(model.buffer[i])) {
                    i--;
                }
                i += 1;

                update_selection(model, i);


                // model.pos = i + 1;
                // model.selection.start = anchor < model.pos ? anchor : model.pos;
                // model.selection.end = anchor > model.pos ? anchor : model.pos;
                // if (model.selection.start == model.selection.end) {
                //     reset_selection_state(model);
                // }

                break;
            }


            // forward one word
            case KEY_ALT_F: {
                reset_selection_state(model);
                // option-right arrow seems to already be mapped to option-F

                if (model.size == 0 || model.pos == model.size) {
                    break; // no text or already at end of line
                }

                // Begin inspection strictly to the right of the cursor
                int i = model.pos + 1;

                // 1. Skip whitespace immediately to the right
                while (i < model.size && iswspace(model.buffer[i])) {
                    i++;
                }

                // 2. Consume word characters to find the word boundary
                while (i < model.size && !iswspace(model.buffer[i])) {
                    i++;
                }

                // 3. Position the cursor at the last character of the word
                model.pos = i;
                break;
            }

            // add the next word to current selection
            case KEY_SHIFT_ALT_F: {
                if (model.pos == model.size) {
                    break;
                }

                // int anchor = model.pos;
                // if (model.selection.end != -1) {
                //     anchor = model.pos == model.selection.start
                //         ? model.selection.end
                //         : model.selection.start;
                // }

                // Begin inspection strictly to the right of the cursor
                int i = model.pos + 1;

                // 1. Skip whitespace immediately to the right
                while (i < model.size && iswspace(model.buffer[i])) {
                    i++;
                }

                // 2. Consume word characters to find the word boundary
                while (i < model.size && !iswspace(model.buffer[i])) {
                    i++;
                }

                // 3. Position the cursor at the last character of the word
                // model.pos = i;


                update_selection(model, i);

                // model.selection.start = anchor < model.pos ? anchor : model.pos;
                // model.selection.end = anchor > model.pos ? anchor : model.pos;
                // if (model.selection.start == model.selection.end) {
                //     reset_selection_state(model);
                // }

                break;
            }


            // delete a char
            case KEY_BACKSPACE:
            case KEY_DC:
            case KEY_DELETE:
            case '\b': {
                // todo delete doesn't normally add the text to the copy/kill buffer. But, to support "undo"
                //  we would need to add the deleted text to an undo buffer. And add some intelligence that
                //  multiple single deletes at the same cursor location in a certain window of time should be merged, etc.

                if (model.selection.start != -1) {
                    delete_selection(model);
                    model.pos = model.selection.start;
                } else if (model.pos > 0) {
                    wmemmove(
                        &model.buffer[model.pos - 1],
                        &model.buffer[model.pos],
                        model.size - model.pos + 1
                    );
                    model.pos--;
                    model.size--;
                }
                reset_selection_state(model);
                break;
            }
            // Cut to End of Line (Ctrl-K / Kill)
            case KEY_CTRL_K: {
                int cut_len = model.size - model.pos;
                if (cut_len > 0) {
                    // Save to internal kill buffer
                    wmemcpy(model.kill_ring, &model.buffer[model.pos], cut_len);
                    model.kill_ring[cut_len] = L'\0';
                    model.kill_size = cut_len;

                    // Synchronize with OS clipboard
                    copy_to_system_clipboard(model.kill_ring, cut_len);

                    // Truncate buffer
                    model.buffer[model.pos] = L'\0';
                    model.size = model.pos;
                }
                reset_selection_state(model);
                break;
            }

            // Cut to Start of Line (Ctrl-U)
            case KEY_CTRL_U: {
                int cut_len = model.pos;
                if (cut_len > 0) {
                    wmemcpy(model.kill_ring, model.buffer, cut_len);
                    model.kill_ring[cut_len] = L'\0';
                    model.kill_size = cut_len;

                    copy_to_system_clipboard(model.kill_ring, cut_len);

                    wmemmove(model.buffer,
                             &model.buffer[model.pos],
                             model.size - model.pos + 1);

                    model.size -= cut_len;
                    model.pos = 0;
                }
                reset_selection_state(model);
                break;
            }


            // Cut Previous Word (Ctrl-W)
            case KEY_CTRL_W: {
                if (model.pos == 0) break;

                int i = model.pos - 1;
                while (i >= 0 && iswspace(model.buffer[i])) i--;
                while (i >= 0 && !iswspace(model.buffer[i])) i--;
                int word_start = i + 1;
                int cut_len = model.pos - word_start;

                if (cut_len > 0) {
                    wmemcpy(model.kill_ring, &model.buffer[word_start], cut_len);
                    model.kill_ring[cut_len] = L'\0';
                    model.kill_size = cut_len;

                    copy_to_system_clipboard(model.kill_ring, cut_len);

                    wmemmove(&model.buffer[word_start],
                             &model.buffer[model.pos],
                             model.size - model.pos + 1);

                    model.size -= cut_len;
                    model.pos = word_start;
                }
                reset_selection_state(model);
                break;
            }


            // cut current selection
            case KEY_CTRL_X: {
                if (model.selection.start == -1) break;

                int sel_len = model.selection.end - model.selection.start;
                log_printf("KEY_CTRL_X: sel start:%d, end:%d, sel_len: %d, '%.*ls'\n",
                           model.selection.start, model.selection.end, sel_len, sel_len,
                           &model.buffer[model.selection.start]);

                int cut_len = model.selection.end - model.selection.start;
                if (cut_len > 0) {
                    copy_selection(model);
                    delete_selection(model);
                    model.pos = model.selection.start;
                }
                reset_selection_state(model);
                break;
            }


            // Copy previous Word (Alt-W)
            case KEY_ALT_W: {
                // todo (rob) should this cause the previous word to become the selected text?
                // Determine the boundary to copy (e.g., previous word or marked range)
                if (model.pos == 0) break;

                int i = model.pos - 1;
                while (i >= 0 && iswspace(model.buffer[i])) i--;
                while (i >= 0 && !iswspace(model.buffer[i])) i--;
                int word_start = i + 1;
                int copy_len = model.pos - word_start;

                if (copy_len > 0) {
                    // 1. Copy text into the internal kill ring
                    wmemcpy(model.kill_ring, &model.buffer[word_start], copy_len);
                    model.kill_ring[copy_len] = L'\0';
                    model.kill_size = copy_len;

                    // 2. Synchronize with OS clipboard
                    copy_to_system_clipboard(model.kill_ring, copy_len);

                    // 3. DO NOT delete text from model.buffer (buffer and pos stay unchanged)
                }
                break;
            }

            // copy current selection
            case KEY_CTRL_C: {
                if (model.selection.start == -1) break;

                int copy_len = model.selection.end - model.selection.start;
                copy_selection(model);

                // todo animate copy action by blinking selection

                break;
            }

            // select all
            case KEY_ALT_A: {
                model.selection.start = 0;
                model.selection.end = model.size;
                model.selection_anchor = 0;
                model.pos = model.size;
                break;
            }


            // Paste / Yank (Ctrl-Y)
            case KEY_CTRL_Y:
            case KEY_CTRL_V: {
                wchar_t paste_buf[TEXT_LINE_BUFFER_CAPACITY];
                size_t paste_len = paste_from_system_clipboard(paste_buf, TEXT_LINE_BUFFER_CAPACITY, true);

                if (paste_len == 0 && model.kill_size > 0) {
                    wmemcpy(paste_buf, model.kill_ring, model.kill_size);
                    paste_len = model.kill_size;
                    paste_buf[paste_len] = L'\0';
                }

                if (paste_len > 0) {
                    if (model.selection.start != -1) {
                        // we're replacing the selection with the pasted text
                        delete_selection(model);
                        model.pos = model.selection.start;
                        reset_selection_state(model);
                    }

                    // Clamp to remaining capacity
                    if (model.size + (int) paste_len >= model.capacity) {
                        paste_len = model.capacity - 1 - model.size;
                    }

                    wmemmove(&model.buffer[model.pos + paste_len],
                             &model.buffer[model.pos],
                             model.size - model.pos + 1);

                    wmemcpy(&model.buffer[model.pos], paste_buf, paste_len);
                    model.pos += (int) paste_len;
                    model.size += (int) paste_len;
                }
                break;
            }

            case KEY_PASTE_START: {
                // paste from OS System command-V
                // todo (rob) if there is a current selection, replace it with the new text

                wint_t paste_ch;
                int p_type;

                while ((p_type = wget_wch(context.win.get(), &paste_ch)) != ERR) {
                    if (p_type == KEY_CODE_YES && paste_ch == KEY_PASTE_END) {
                        break; // Finished consuming bracketed paste
                    }

                    // Sanitize characters: convert newlines, carriage returns, and control chars to spaces
                    if (paste_ch == L'\n' || paste_ch == L'\r' || iswcntrl(paste_ch)) {
                        paste_ch = L' ';
                    }

                    // Insert into buffer if space permits
                    if (model.size < model.capacity - 1) {
                        wmemmove(&model.buffer[model.pos + 1],
                                 &model.buffer[model.pos],
                                 model.size - model.pos + 1);

                        model.buffer[model.pos] = (wchar_t) paste_ch;
                        model.pos++;
                        model.size++;
                    }
                }

                break;
            }

            default: {
                // unknown key combination
                log_printlnf("TextLineInputController::handle_key: unhandled key_code or ctrl-key event: %s",
                             key_event.repr().c_str());
                return false;
            }
        } // switch (key)
    } else if (key_event.isCharacter()) {
        // regular printable Unicode characters
        // todo, someday, investigate what it means for a Unicode character to be non-printable
        if (iswprint(key_event.character) && model.size < model.capacity - 1) {
            wmemmove(&model.buffer[model.pos + 1],
                     &model.buffer[model.pos],
                     model.size - model.pos + 1
            );

            model.buffer[model.pos] = key_event.character;
            model.pos++;
            model.size++;

            // todo (rob) if there is a current selection, replace it with the new text
            reset_selection_state(model);
        } else {
            // unknown
            log_printlnf("TextLineInputController::handle_key: unknown event: %s", key_event.repr().c_str());
            return false;
        }

        /*switch () {
                // jump to beginning of line
            case KEY_CTRL_A:
            case KEY_CTRL_ALT_LEFT:
            case KEY_HOME: {
                model.pos = 0;
                reset_selection_state(model);
                break;
            }

                // jump to end of line
            case KEY_CTRL_E:
            case KEY_END: {
                model.pos =  model.size;
                reset_selection_state(model);
                break;
            }

                // back one char
            case KEY_CTRL_B:
            case KEY_LEFT: {
                if ( model.pos > 0) model.pos--;
                reset_selection_state(model);
                break;
            }

                // Shift-Left arrow : add the previous character to current selection
            case KEY_SLEFT: {
                log_printf("\nGot KEY_SLEFT. pos:%d, sel: [%d, %d)\n", model.pos, model.selection.start, model.selection.end);

                if (model.pos > 0) {
                    update_selection(model, model.pos - 1);
                }

                // if ( model.pos > 0 ) {
                //     if (model.selection.end == -1 ) {
                //         // start of new selection
                //         model.selection.end = model.pos;
                //         model.selection.start = --model.pos;
                //     }  else if (model.pos > model.selection.start) {
                //         //shrinking an existing selection
                //         model.selection.end = --model.pos;
                //     }else {
                //         // expanding an existing selection
                //         model.selection.start = --model.pos;
                //     }
                // }

                log_printf("\nAfter KEY_SLEFT. pos:%d, sel: [%d, %d)\n", model.pos, model.selection.start, model.selection.end);

                break;
            }

                // forward one character
            case KEY_CTRL_F:
            case KEY_RIGHT: {
                if ( model.pos < model.size ) model.pos++;
                reset_selection_state(model);
                break;
            }

                // Shift-Right arrow: add next character to current selection
            case KEY_SRIGHT: {
                log_printf("\nGot KEY_SRIGHT. pos:%d, sel: [%d, %d)\n", model.pos, model.selection.start, model.selection.end);

                if (model.pos < model.size ) {
                    update_selection(model, model.pos + 1);
                }

                // if (model.pos < model.size) {
                //     if (model.selection.end == -1 ) {
                //         // start of new selection
                //         model.selection.start = model.pos;
                //         model.selection.end = ++model.pos;
                //     } else if (model.pos < model.selection.end ) {
                //         //shrinking an existing selection
                //         model.selection.start = ++model.pos;
                //     } else {
                //         // expanding an existing selection
                //         model.selection.end = ++model.pos;
                //     }
                // }


                log_printf("\nAfter KEY_SRIGHT. pos:%d, sel: [%d, %d)\n", model.pos, model.selection.start, model.selection.end);
                break;
            }

                // back one word
            case KEY_ALT_B: {
                reset_selection_state(model);
                if ( model.pos == 0) {
                    break; // Already at the start; no model. transition needed
                }

                // Begin inspection strictly to the left of the cursor
                int i = model.pos - 1;
                // 1. Skip whitespace immediately to the left
                while (i >= 0 && iswspace(model.buffer[i])) {
                    i--;
                }

                // 2. Consume word characters to find the word boundary
                while (i >= 0 && !iswspace(model.buffer[i])) {
                    i--;
                }

                // 3. Position the cursor at the first character of the word
                model.pos = i + 1;
                break;
            }

                // add the previous word to current selection
            case KEY_SHIFT_ALT_B: {
                if (model.pos == 0) {
                    break;
                }

                // int anchor = model.pos;
                // if (model.selection.end != -1) {
                //     anchor = model.pos == model.selection.start
                //         ? model.selection.end
                //         : model.selection.start;
                // }

                // Begin inspection strictly to the left of the cursor
                int i = model.pos - 1;
                // 1. Skip whitespace immediately to the left
                while (i >= 0 && iswspace(model.buffer[i])) {
                    i--;
                }

                // 2. Consume word characters to find the word boundary
                while (i >= 0 && !iswspace(model.buffer[i])) {
                    i--;
                }
                i += 1;

                update_selection(model, i);


                // model.pos = i + 1;
                // model.selection.start = anchor < model.pos ? anchor : model.pos;
                // model.selection.end = anchor > model.pos ? anchor : model.pos;
                // if (model.selection.start == model.selection.end) {
                //     reset_selection_state(model);
                // }

                break;
            }


                // forward one word
            case KEY_ALT_F: {
                reset_selection_state(model);
                // option-right arrow seems to already be mapped to option-F

                if (model.size == 0 || model.pos == model.size ) {
                    break; // no text or already at end of line
                }

                // Begin inspection strictly to the right of the cursor
                int i = model.pos + 1;

                // 1. Skip whitespace immediately to the right
                while ( i < model.size && iswspace(model.buffer[i])) {
                    i++;
                }

                // 2. Consume word characters to find the word boundary
                while ( i < model.size && !iswspace(model.buffer[i])) {
                    i++;
                }

                // 3. Position the cursor at the last character of the word
                model.pos = i;
                break;

            }

                // add the next word to current selection
            case KEY_SHIFT_ALT_F: {
                if (model.pos == model.size) {
                    break;
                }

                // int anchor = model.pos;
                // if (model.selection.end != -1) {
                //     anchor = model.pos == model.selection.start
                //         ? model.selection.end
                //         : model.selection.start;
                // }

                // Begin inspection strictly to the right of the cursor
                int i = model.pos + 1;

                // 1. Skip whitespace immediately to the right
                while ( i < model.size && iswspace(model.buffer[i])) {
                    i++;
                }

                // 2. Consume word characters to find the word boundary
                while ( i < model.size && !iswspace(model.buffer[i])) {
                    i++;
                }

                // 3. Position the cursor at the last character of the word
                // model.pos = i;


                update_selection(model, i);

                // model.selection.start = anchor < model.pos ? anchor : model.pos;
                // model.selection.end = anchor > model.pos ? anchor : model.pos;
                // if (model.selection.start == model.selection.end) {
                //     reset_selection_state(model);
                // }

                break;
            }


                // delete a char
            case KEY_BACKSPACE:
            case KEY_DC:
            case 127:
            case '\b': {
                // todo delete doesn't normally add the text to the copy/kill buffer. But, to support "undo"
                //  we would need to add the deleted text to an undo buffer. And add some intelligence that
                //  multiple single deletes at the same cursor location in a certain window of time should be merged, etc.

                if (model.selection.start != -1){
                    delete_selection(model);
                    model.pos = model.selection.start;
                }
                else if (model.pos > 0) {
                    wmemmove(
                         &model.buffer[model.pos - 1],
                         &model.buffer[model.pos],
                         model.size - model.pos + 1
                    );
                    model.pos--;
                    model.size--;
                }
                reset_selection_state(model);
                break;
            }
                // Cut to End of Line (Ctrl-K / Kill)
            case KEY_CTRL_K: {
                int cut_len = model.size - model.pos;
                if (cut_len > 0) {
                    // Save to internal kill buffer
                    wmemcpy(model.kill_ring, &model.buffer[model.pos], cut_len);
                    model.kill_ring[cut_len] = L'\0';
                    model.kill_size = cut_len;

                    // Synchronize with OS clipboard
                    copy_to_system_clipboard(model.kill_ring, cut_len);

                    // Truncate buffer
                    model.buffer[model.pos] = L'\0';
                    model.size = model.pos;
                }
                reset_selection_state(model);
                break;
            }

                // Cut to Start of Line (Ctrl-U)
            case KEY_CTRL_U: {
                int cut_len = model.pos;
                if (cut_len > 0) {
                    wmemcpy(model.kill_ring, model.buffer, cut_len);
                    model.kill_ring[cut_len] = L'\0';
                    model.kill_size = cut_len;

                    copy_to_system_clipboard(model.kill_ring, cut_len);

                    wmemmove(model.buffer,
                             &model.buffer[model.pos],
                             model.size - model.pos + 1);

                    model.size -= cut_len;
                    model.pos = 0;
                }
                reset_selection_state(model);
                break;
            }



                // Cut Previous Word (Ctrl-W)
            case KEY_CTRL_W: {
                if (model.pos == 0) break;

                int i = model.pos - 1;
                while (i >= 0 && iswspace(model.buffer[i])) i--;
                while (i >= 0 && !iswspace(model.buffer[i])) i--;
                int word_start = i + 1;
                int cut_len = model.pos - word_start;

                if (cut_len > 0) {
                    wmemcpy(model.kill_ring, &model.buffer[word_start], cut_len);
                    model.kill_ring[cut_len] = L'\0';
                    model.kill_size = cut_len;

                    copy_to_system_clipboard(model.kill_ring, cut_len);

                    wmemmove(&model.buffer[word_start],
                             &model.buffer[model.pos],
                             model.size - model.pos + 1);

                    model.size -= cut_len;
                    model.pos = word_start;
                }
                reset_selection_state(model);
                break;
            }


                // cut current selection
            case KEY_CTRL_X: {
                if (model.selection.start == -1 ) break;

                int sel_len = model.selection.end - model.selection.start;
                log_printf("KEY_CTRL_X: sel start:%d, end:%d, sel_len: %d, '%.*ls'\n",
                    model.selection.start, model.selection.end, sel_len, sel_len, &model.buffer[model.selection.start]);

                int cut_len = model.selection.end - model.selection.start;
                if (cut_len > 0) {
                    copy_selection(model);
                    delete_selection(model);
                    model.pos = model.selection.start;
                }
                reset_selection_state(model);
                break;
            }


                 // Copy previous Word (Alt-W)
            case KEY_ALT_W: {
                // todo (rob) should this cause the previous word to become the selected text?
                // Determine the boundary to copy (e.g., previous word or marked range)
                if (model.pos == 0) break;

                int i = model.pos - 1;
                while (i >= 0 && iswspace(model.buffer[i])) i--;
                while (i >= 0 && !iswspace(model.buffer[i])) i--;
                int word_start = i + 1;
                int copy_len = model.pos - word_start;

                if (copy_len > 0) {
                    // 1. Copy text into the internal kill ring
                    wmemcpy(model.kill_ring, &model.buffer[word_start], copy_len);
                    model.kill_ring[copy_len] = L'\0';
                    model.kill_size = copy_len;

                    // 2. Synchronize with OS clipboard
                    copy_to_system_clipboard(model.kill_ring, copy_len);

                    // 3. DO NOT delete text from model.buffer (buffer and pos stay unchanged)
                }
                break;
            }

                // copy current selection
            case KEY_CTRL_C: {
                if (model.selection.start == -1 ) break;

                int copy_len = model.selection.end - model.selection.start;
                copy_selection(model);

                // todo animate copy action by blinking selection

                break;
            }

                // select all
            case KEY_ALT_A: {
                model.selection.start = 0;
                model.selection.end = model.size;
                model.selection_anchor = 0;
                model.pos = model.size;
                break;
            }


                // Paste / Yank (Ctrl-Y)
            case KEY_CTRL_Y:
            case KEY_CTRL_V: {
                wchar_t paste_buf[TEXT_LINE_BUFFER_CAPACITY];
                size_t paste_len = paste_from_system_clipboard(paste_buf, TEXT_LINE_BUFFER_CAPACITY, true);

                if (paste_len == 0 && model.kill_size > 0) {
                    wmemcpy(paste_buf, model.kill_ring, model.kill_size);
                    paste_len = model.kill_size;
                    paste_buf[paste_len] = L'\0';
                }

                if (paste_len > 0) {
                    if (model.selection.start != -1 ) {
                        // we're replacing the selection with the pasted text
                        delete_selection(model);
                        model.pos = model.selection.start;
                        reset_selection_state(model);
                    }

                    // Clamp to remaining capacity
                    if (model.size + (int)paste_len >= model.capacity) {
                        paste_len = model.capacity - 1 - model.size;
                    }

                    wmemmove(&model.buffer[model.pos + paste_len],
                             &model.buffer[model.pos],
                             model.size - model.pos + 1);

                    wmemcpy(&model.buffer[model.pos], paste_buf, paste_len);
                    model.pos += (int)paste_len;
                    model.size += (int)paste_len;
                }
                break;
            }



            default: {
                // normal text to add
                // todo this filters out wide chars, change to accept them.
                if ( key_event < 0x80 && isprint(key_event) && model.size < model.capacity - 1) {
                    wmemmove(&model.buffer[model.pos + 1],
                             &model.buffer[model.pos],
                             model.size - model.pos + 1
                    );

                    model.buffer[model.pos] = key_event;
                    model.pos++;
                    model.size++;

                    // todo (rob) if there is a current selection, replace it with the new text
                    reset_selection_state(model);

                } else if ( key_event == KEY_PASTE_START) {
                    // paste from OS System command-V
                    // todo (rob) if there is a current selection, replace it with the new text

                    wint_t paste_ch;
                    int p_type;

                    while ((p_type = wget_wch(context.win.get(), &paste_ch)) != ERR) {
                        if (p_type == KEY_CODE_YES && paste_ch == KEY_PASTE_END) {
                            break; // Finished consuming bracketed paste
                        }

                        // Sanitize characters: convert newlines, carriage returns, and control chars to spaces
                        if (paste_ch == L'\n' || paste_ch == L'\r' || iswcntrl(paste_ch)) {
                            paste_ch = L' ';
                        }

                        // Insert into buffer if space permits
                        if (model.size < model.capacity - 1) {
                            wmemmove(&model.buffer[model.pos + 1],
                                     &model.buffer[model.pos],
                                     model.size - model.pos + 1);

                            model.buffer[model.pos] = (wchar_t)paste_ch;
                            model.pos++;
                            model.size++;
                        }
                    }

                } else {
                    // we don't accept this char
                    return false;

                }
            }
        }*/
    }

    TextLineInputView::draw(context, model);
    return true;

} // TextLineInputController::handle_key

bool TextLineInputController::handle_mouse_event(
    const WidgetContext &context,
    TextLineInputModel &model,
    TextLineInputView &view,
    const MEVENT &event) {
    return false;
}

void TextLineInputController::focusEnter(
    const WidgetContext &context,
    TextLineInputModel &model,
    TextLineInputView &view) {
    curs_set(1);
}

void TextLineInputController::focusExit(
    const WidgetContext &context,
    TextLineInputModel &model,
    TextLineInputView &view) {
}


std::shared_ptr<TextLineInputWidget> create_text_widget(WINDOW *parent, int width) {
    TextLineInputModel m{};
    TextLineInputView v{};
    TextLineInputController c{};

    std::shared_ptr<TextLineInputWidget> widget = std::make_shared<TextLineInputWidget>(m, v, c, WT_INPUT_TEXT);

    return widget;
}
} // namespace mazes_n_things
