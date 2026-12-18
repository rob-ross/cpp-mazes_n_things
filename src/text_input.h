//  text_input.h
//
//  Created by Rob Ross on 12/17/26.
//
//  Copyright (c) 2026.  All rights reserved.


#ifndef MAZES_N_THINGS_TEXT_INPUT_H
#define MAZES_N_THINGS_TEXT_INPUT_H

#include "widget.h"

namespace mazes_n_things {


// -----------------------------------------------------------------
//   Single Line Text Input
// -----------------------------------------------------------------

constexpr int TEXT_LINE_BUFFER_CAPACITY = 256;


// Model for a single-line text input window.
// 'capacity' is max bytes the text model holds. assume utf-8
// 'size' is the current number of bytes in the  buffer
// 'pos' is the insertion point of the model. This is represented in the view by the screen cursor location
//  new text is inserted just before this point.
//  pos == 0: insert before buffer[0].
//  0 < pos < size: insert before buffer[pos].
// pos == size: insert after the last stored character.
//
// 'selection' is [-1,-1) if there is no text selection in the model, otherwise it is the half-open [start,end) range of the buffer
// 'scroll_offset' is the buffer position of the leftmost buffer character displayed in the viewport.
// When the cursor is a vertical line, the position of the cursor indicates the cell just before where the next
// insertion will take place. If the cursor is a block, think of the left vertical edge of the block as the vertical
// cursor indicator. Text will be added after this position. It will appear that the char in the block is replaced and
// all text from that position is shifted right by one position. But really text is being added at that pos and the
// rest of the text right shifted by one position.



class TextLineInputModel {
public:
    int capacity{TEXT_LINE_BUFFER_CAPACITY};
    int size{};
    int pos{}; // range from 0 to  size. Pos is where the next character will appear when typed.
    // selection is currently continuous, i.e, no disjoint selections
    HalfOpenRange selection{}; // populated when text is selected
    int selection_anchor{};
    int scroll_offset{}; // First character visible in viewport
    wchar_t buffer[TEXT_LINE_BUFFER_CAPACITY]{};
    wchar_t kill_ring[TEXT_LINE_BUFFER_CAPACITY]{}; // App-level cut/copy buffer
    int kill_size{};
};

class TextLineInputView {
public:
    static void draw( const WidgetContext& context, const TextLineInputModel& model) ;
};


class TextLineInputController {
public:
    static bool handle_key(const WidgetContext &context, TextLineInputModel &model, TextLineInputView &view, const EventInfo &key_event);
    bool handle_mouse_event( const WidgetContext& context, TextLineInputModel& model, TextLineInputView& view, const MEVENT &event ) ;
    static void focusEnter(const WidgetContext &context, TextLineInputModel &model, TextLineInputView &view);
    static void focusExit(const WidgetContext &context, TextLineInputModel &model, TextLineInputView &view);
};

using TextLineInputWidget = Widget<TextLineInputModel, TextLineInputView, TextLineInputController>;

std::shared_ptr<TextLineInputWidget> create_text_widget(WINDOW * parent, int width);


} // namespace mazes_n_things

#endif //MAZES_N_THINGS_TEXT_INPUT_H
