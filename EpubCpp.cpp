#include <iostream>
#include <regex>
#include <map>
#include <queue>
#include <exception>
extern "C" {
#include <archive.h>
#include <archive_entry.h>
#include <libxml/list.h>
#include <libxml/parser.h>
#include <libxml/HTMLparser.h>
};

using namespace std;

class EpubError : public exception
{
 string reason;
 public:
 EpubError (string reason) : reason (reason) {}
 virtual string what_happened ()
 {
  return reason;
 }
};

class EpubAllocationError : public EpubError {
EpubAllocationError () : EpubError("EpubAllocationError") {} };

class EpubNoAppropriateFilterError : public EpubError {
EpubNoAppropriateFilterError () : EpubError("EpubNoAppropriateFilterError") {} };


class EpubNoAppropriateFormatError : public EpubError {
EpubNoAppropriateFormatError () : EpubError("EpubNoAppropriateFormatError") {} };


class EpubFileNotReadableError : public EpubError {
EpubFileNotReadableError () : EpubError("EpubFileNotReadableError") {} };


struct epub_handle {
	epub_handle (string filename)
	{
		init (filename);
	}
	~epub_handle ()
	{
		archive_read_free (ar);
	}


	void init (string& fn)
	{
		int r(0);
		ar=archive_read_new ();
		ent=archive_entry_new ();

		if (!ar)
			throw EpubAllocationError();

		try{
			r = archive_read_support_filter_all (ar);

			if (r)
				throw EpubNoAppropriateFilterError ();

			r = archive_read_support_format_all (ar);

			if (r)
				throw EpubNoAppropriateFormatError ();

			r = archive_read_open_filename (ar, fn.c_str (), 1054);

			if (r)
			{
				throw EpubFileNotReadableError();
			}
		}catch(EpubError& error)
		{
			delete this;
			throw;
		}
	}
	struct archive_entry*
		next (map<string, string>& cont_b)
	{
		
		int r(0);
		do {
			r=(archive_read_next_header (ar, &ent));
			if (r) break;
			if (archive_entry_size (ent)<=105400)
				break;
		} while (1);
		
		if (r) throw r;
		string cont="";
		char buf[1054];

		try {
			while (1)
			{
				r=archive_read_data (ar, buf, 1054);
				if (!r) break;
				cont=cont+string (buf, r);
			}
			cont_b[string (archive_entry_pathname (ent))]=cont;
		} catch (exception& exp)
		{
			cerr << archive_entry_size (ent)
				<< " "
				<< archive_entry_pathname (ent)
				<< endl;
			cont_b[string (archive_entry_pathname (ent))]=string("");
		}
		return ent;
	}

	struct archive *ar;
	struct archive_entry *ent;
};

char *findd (xmlNodePtr p, char *name)
{
		while (p)
		{
				if (!strcmp ((char*)p->name, name))
						return(char*) p->children->content;
				p=p->next;
		}
		return (0);
}

class Speaker {
 public:
  virtual int speak_section (
    string, string) = 0;
};

class Section {
 string tag_name;
 string text;

 public:
 section (string tag_name,
   string text) : tag_name(tag_name),
 text(text)
 {}

 section () {}

 set_tagname (string name)
 {
  tag_name=name;
 }

 set_text (string txt)
 {
  text=txt;
 }
 
 speak (Speaker& spk)
 {
  spk.speak_section (
    tag_name,
    text);
 }
};

void
Show_Txt (xmlNodePtr p, Speaker& speaker)
{
		if (!p) return;
  queue<xmlNodePtr> chain;
  chain.push (p);

  Section section;

		while (!chain.empty())
		{
   p=chain.front();
   chain.pop();
				if (p->name && strcmp ("text",(char*) p->name)
				&& p->children && p->children->content
				)
				{
						if (strcmp ((char*)p->name, "title")==0
						|| strcmp ((char*)p->name, "style")==0
						|| strcmp ((char*)p->name, "a")==0

						) 
						{
       chain.push (p->next)
								continue;
						}

						char *txtp=(char*)(p->children->content);
						for (;txtp && *txtp && isspace (*txtp); txtp++);
						if (txtp && *txtp){
														puts (txtp);
           section.set_tagname (
             string ((char*)p->name));
           section.set_text (
             string (txtp));
           section.speak (speaker);
      }
				}
    chain.push (p->children)
    chain.push (p->next)
		}
}

void ShoP (xmlNodePtr p,
  map<string, string>& mm,
  Speaker& speaker
  )
{
		if (!p) return;

		p = p->children;
		regex htmlrx("^.*.x?html?$");

  queue<xmlNodePtr> chain;
  chain.push (p)

		while (!chain.empty ())
		{
   p=chain.front();
   chain.pop ();

				if (p->name && !strcmp ("metadata",(char*) p->name))
				{
				xmlNodePtr xp = p->children;
				}else
				if (p->name && !strcmp ("manifest", (char*)p->name))
				{
					xmlNodePtr xp = p->children;
     queue<xmlNodePtr> chainp;

     chainp.push (xp);
					while (!chainp.empty())
					{
							char *txt=findd ((xmlNodePtr)xp->properties, "href");
							xp=chainp.front();
       chainp.pop();

       chainp.push (xp->next);
							if (!txt)
								continue;
							do {
								if (!regex_match (string (txt),
											htmlrx))
									continue;
								for (auto& cont_: mm)
								{
									const char *xnn=cont_.first.c_str ();
									if (strlen (txt)>strlen (xnn))
									{
										continue;
									}
									if (string (&xnn[strlen(xnn)-strlen(txt)])==string (txt))
									{
										xmlDocPtr dp= xmlReadMemory (cont_.second.c_str(),
												cont_.second.length(),"utf-8", 0, 0);
										Show_Txt (dp->children,
            speaker
            );
									}
								}
							} while (0);
					}
				}
    chain.push (p->next)
		}
}

class Texty : public Speaker
{
  virtual int speak_section (
    string tagname, string text)
  {
   puts(tagname.c_str ());
   puts(text.c_str ());
  }
};

int main (int argsc, char **args)
{
 Texty speaker;
	epub_handle* ep=new epub_handle(string (args[1]));
	map<string, string> cont_b;
	while (1)
	{
		try {
			ep->next (cont_b);
		} catch (int& er)
		{
			break;
		}
	}
	regex opf("^.*opf.*$");
	for (auto& cont_: cont_b)
	{
		if (!regex_match (cont_.first, opf))
			continue;
		xmlDocPtr dp= xmlReadMemory (cont_.second.c_str(),
				cont_.second.length(),
				"utf-8", 0, 0);

		do {
				if (!dp) break;
				ShoP (dp->children, cont_b,
      speaker
      );
				xmlFreeDoc (dp);
		} while (0);
	}
	return( 0 );
}
