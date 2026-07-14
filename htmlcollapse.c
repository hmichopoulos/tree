/* $Copyright: $
 * Copyright (c) 2026 by Charalampos Michopoulos
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307  USA
 */
#include "tree.h"

extern struct Flags flag;
extern char *hversion;
extern char *host, *title;
extern const char *charset;

extern FILE *outfile;

extern const struct linedraw *linedraw;

/* Shared with the classic HTML emitter (html.c): */
extern size_t htmldirlen;
char *class(struct _info *info);

/*
 * The collapsible HTML emitter renders directories as nested
 * <details>/<summary> elements (closed by default), so the tree can be
 * expanded and collapsed in the browser without any external assets or
 * JavaScript frameworks.  Files are rendered as plain leaf entries.  Name
 * escaping (html_encode) and the optional hyperlink behavior match the
 * classic -H output.
 */

void htmlcol_intro(void)
{
  fprintf(outfile,
      "<!DOCTYPE html>\n"
      "<html>\n"
      "<head>\n"
      " <meta http-equiv=\"Content-Type\" content=\"text/html; charset=%s\">\n"
      " <meta name=\"Author\" content=\"Made by 'tree'\">\n"
      " <meta name=\"GENERATOR\" content=\"", charset ? charset : "iso-8859-1");
  print_version(false);
  fprintf(outfile, "\">\n"
      " <title>%s</title>\n"
      " <style type=\"text/css\">\n"
      "  BODY { font-family : monospace, sans-serif; color: black;}\n"
      "  DETAILS { margin-left: 1em; }\n"
      "  SUMMARY { cursor: pointer; }\n"
      "  .ENTRY { margin-left: 1em; }\n"
      "  A:visited { text-decoration : none; margin : 0px; padding : 0px;}\n"
      "  A:link    { text-decoration : none; margin : 0px; padding : 0px;}\n"
      "  A:hover   { text-decoration: underline; background-color : yellow; margin : 0px; padding : 0px;}\n"
      "  A:active  { margin : 0px; padding : 0px;}\n"
      "  .VERSION { font-size: small; font-family : arial, sans-serif; }\n"
      "  .NORM  { color: black;  }\n"
      "  .FIFO  { color: purple; }\n"
      "  .CHAR  { color: yellow; }\n"
      "  .DIR   { color: blue;   }\n"
      "  .BLOCK { color: yellow; }\n"
      "  .LINK  { color: aqua;   }\n"
      "  .SOCK  { color: fuchsia;}\n"
      "  .EXEC  { color: green;  }\n"
      " </style>\n"
      "</head>\n"
      "<body>\n"
      "\t<h1>%s</h1>\n", title, title);
  fprintf(outfile,
      "\t<button type=\"button\" onclick=\"treeToggle(true)\">Expand all</button>\n"
      "\t<button type=\"button\" onclick=\"treeToggle(false)\">Collapse all</button>\n"
      "\t<script>\n"
      "\tfunction treeToggle(open) {\n"
      "\t  var d = document.querySelectorAll('details');\n"
      "\t  for (var i = 0; i < d.length; i++) d[i].open = open;\n"
      "\t}\n"
      "\t</script>\n");
}

void htmlcol_outtro(void)
{
  fprintf(outfile,"\t<hr>\n");
  fprintf(outfile,"\t<p class=\"VERSION\">\n");
  fprintf(outfile,hversion,linedraw->copy, linedraw->copy, linedraw->copy, linedraw->copy);
  fprintf(outfile,"\t</p>\n");
  fprintf(outfile,"</body>\n");
  fprintf(outfile,"</html>\n");
}

int htmlcol_printinfo(char *dirname, struct _info *file, int level)
{
  UNUSED(dirname);UNUSED(file);UNUSED(level);

  /* Indentation is handled structurally by the nested <details> elements,
   * so nothing to emit here. */
  return 0;
}

/* Emit the <a> element for an entry, reproducing the optional hyperlink
 * behavior of the classic -H output. */
static void htmlcol_anchor(char *dirname, char *filename, struct _info *file, int descend)
{
  int i;

  fprintf(outfile,"<a");
  if (file) {
    if (flag.force_color) fprintf(outfile," class=\"%s\"", class(file));
    if (file->comment) {
      fprintf(outfile," title=\"");
      for(i=0; file->comment[i]; i++) {
	html_encode(outfile, file->comment[i]);
	if (file->comment[i+1]) fprintf(outfile, "\n");
      }
      fprintf(outfile, "\"");
    }

    if (!flag.nolinks) {
      fprintf(outfile," href=\"%s",host);
      if (dirname != NULL) {
	size_t len = strlen(dirname);
	size_t off = (len >= htmldirlen? htmldirlen : 0);
	url_encode(outfile, dirname + (flag.htmloffset? off : 0));
	if (strcmp(dirname, filename) != 0) {
	  if (dirname[strlen(dirname)-1] != '/') putc('/', outfile);
	  url_encode(outfile, filename);
	}
	fprintf(outfile,"%s\"", (file->isdir && descend < 2?"/":""));
      } else {
	if (host[strlen(host)-1] != '/') putc('/', outfile);
	url_encode(outfile, filename);
	fputc('"', outfile);
      }
    }
  }
  fprintf(outfile, ">");

  if (dirname) html_encode(outfile,filename);
  else html_encode(outfile, host);

  fprintf(outfile,"</a>");
}

int htmlcol_printfile(char *dirname, char *filename, struct _info *file, int descend)
{
  if (descend > 0) {
    /* A directory we are going to descend into becomes a collapsible node. */
    if (file) file->tag = "details";
    fprintf(outfile, "<details><summary>");
    htmlcol_anchor(dirname, filename, file, descend);
    fprintf(outfile, "</summary>");
  } else {
    /* A file (or a directory we do not descend) is a plain leaf entry. */
    if (file) file->tag = "div";
    fprintf(outfile, "<div class=\"ENTRY\">");
    htmlcol_anchor(dirname, filename, file, descend);
  }

  return 1;
}

int htmlcol_error(char *error)
{
  fprintf(outfile, "  [%s]", error);
  return 0;
}

void htmlcol_newline(struct _info *file, int level, int postdir, int needcomma)
{
  UNUSED(file);UNUSED(level);UNUSED(postdir);UNUSED(needcomma);

  fprintf(outfile, "\n");
}

void htmlcol_close(struct _info *file, int level, int needcomma)
{
  UNUSED(level);UNUSED(needcomma);

  fprintf(outfile, "</%s>\n", file? file->tag : "details");
}

void htmlcol_report(struct totals tot)
{
  char buf[256];

  fprintf(outfile,"\t<p>\n");

  if (flag.du) {
    psize(buf, tot.size);
    fprintf(outfile,"%s%s used in ", buf, flag.h || flag.si? "" : " bytes");
  }
  if (flag.d)
    fprintf(outfile,"%ld director%s\n",tot.dirs,(tot.dirs==1? "y":"ies"));
  else
    fprintf(outfile,"%ld director%s, %ld file%s\n",tot.dirs,(tot.dirs==1? "y":"ies"),tot.files,(tot.files==1? "":"s"));

  fprintf(outfile, "\t</p>\n");
}
