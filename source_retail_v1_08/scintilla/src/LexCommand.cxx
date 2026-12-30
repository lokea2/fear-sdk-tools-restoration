// Scintilla source code edit control
/** @file LexCommand.cxx
 ** Lexer for the object commands of WorldEdit. (File name reconstructed.)
 **/

#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <stdio.h>
#include <stdarg.h>

#include "Platform.h"

#include "PropSet.h"
#include "Accessor.h"
#include "StyleContext.h"
#include "KeyWords.h"
#include "Scintilla.h"
#include "SciLexer.h"

#define SCLEX_COMMAND 42
#define SCE_CMD_DEFAULT 0
#define SCE_CMD_COMMENT 1
#define SCE_CMD_COMMAND 2
#define SCE_CMD_MESSAGE 3
#define SCE_CMD_OBJECT 4
#define SCE_CMD_IDENTIFIER 5

static inline bool IsAWordChar(const int ch) {
	return (ch < 0x80) && (isalnum(ch) || ch == '.' || ch == '_' || ch == '-' || ch == '#');
}

static inline bool IsAWordStart(const int ch) {
	return (ch < 0x80) && (isalnum(ch) || ch == '_' || ch == '#');
}

static void ColouriseCommandDoc(unsigned int startPos, int length, int initStyle,
                           WordList *keywordlists[], Accessor &styler) {

	WordList &commands = *keywordlists[0];
	WordList &objects = *keywordlists[1];
	WordList &messages = *keywordlists[2];

	StyleContext sc(startPos, length, initStyle, styler);

	for (; sc.More(); sc.Forward()) {

		switch (sc.state) {
			case SCE_CMD_COMMENT:
				if (sc.atLineEnd) {
					sc.SetState(SCE_CMD_DEFAULT);
				}
				break;
			case SCE_CMD_IDENTIFIER:
				if (!IsAWordChar(sc.ch)) {
					char s[100] = "";
					sc.GetCurrentLowered(s, sizeof(s));
					if (commands.InList(s)) {
						sc.ChangeState(SCE_CMD_COMMAND);
					} else if (messages.InList(s)) {
						sc.ChangeState(SCE_CMD_MESSAGE);
					} else if (objects.InList(s)) {
						sc.ChangeState(SCE_CMD_OBJECT);
					}
					sc.SetState(SCE_CMD_DEFAULT);
				}
				break;
		}

		if (sc.state == SCE_CMD_DEFAULT) {
			if (sc.ch == '/' && sc.chNext == '/') {
				sc.SetState(SCE_CMD_COMMENT);
			} else if (IsAWordStart(sc.ch)) {
				sc.SetState(SCE_CMD_IDENTIFIER);
			}
		}
	}
	sc.Complete();
}

static const char * const commandWordListDesc[] = {
	"Command name keywords",
	"Object name keywords",
	"Message name keywords",
	0
};

LexerModule lmCommand(SCLEX_COMMAND, ColouriseCommandDoc, "cmd", 0, commandWordListDesc);
