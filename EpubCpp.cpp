#include <iostream>
#include <regex>
#include <map>
#include <list>

extern "C" {
#include <archive.h>
#include <archive_entry.h>
#include <libxml/list.h>
#include <libxml/parser.h>
#include <libxml/HTMLparser.h>
};

using namespace std;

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
   throw 1;

  try{
   r = archive_read_support_filter_all (ar);

   if (r)
    throw r;

   r = archive_read_support_format_all (ar);

   if (r)
    throw r;

   r = archive_read_open_filename (ar, fn.c_str (), 1054);

   if (r)
   {
    throw r;
   }
  }catch(int& error)
  {
   delete this;
   throw;
  }
 }
 struct archive_entry* next (map<string, string>& cont_b)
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
   string& data=cont_b[string (archive_entry_pathname (ent))];
   while (1)
   {
    r=archive_read_data (ar, buf, 1054);
    if (!r) break;
    data+=string (buf, r);
   }
  } catch (exception& exp)
  {
   cerr << archive_entry_size (ent) << " " << archive_entry_pathname (ent) << endl;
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

void
Show_Txt (list<char*>& conts, xmlNodePtr p)
{
  list<xmlNodePtr> visits={p};
  static map<xmlNodePtr,short> _visitseds={};
  auto check_add =[&](xmlNodePtr x) -> void
  {
    if (!x) return;

    short& addr=_visitseds[x];
    if (addr) return;
    addr=1;
    visits.push_back(x);
  };

  while (!visits.empty())
  {
    auto cur=visits.front();
    visits.pop_front ();
    if (!cur) continue;

    check_add(cur->next);
    check_add(cur->children);
    if (!cur->name || !cur->children)
      continue;
    string tag{(char*)cur->name};

    static list<string> tags_to_ignore={ "title", "style", "a", "span", "i"};
    auto ignore=[&](string& me) -> bool
    {
      for(string& res: tags_to_ignore)
	if(res==me)
	  return 1;
      return 0;
    };

    if ((tag=="text") || !cur->children->content)
      continue;

    char* contents=(char*)cur->children->content;

    if (ignore (tag))
    {
      continue;
    }
    char *txtp=(char*)contents;

    if (!txtp) continue;
    while (isspace (*txtp)) txtp++;
    if (txtp && *txtp) {
      conts.push_back({txtp});
    }
  }
}

void ShoP (xmlNodePtr p, map<string, string>& mm)
{
  if (!p) return;

  p = p->children;
  regex htmlrx("^.*.x?html?$");

  while (p)
  {
    auto cur=p;
    p=p->next;

    if (!cur->name) continue;
    string tagname{(char*)cur->name};

    if (tagname=="metadata")
    {
      xmlNodePtr xp = cur->children;
    }else
    if (tagname=="manifest")
    {
     xmlNodePtr xp = cur->children;

     while (xp)
     {
       char *txt=findd ((xmlNodePtr)xp->properties, "href");
       xp=xp->next;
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
	  list<char*> res;
          Show_Txt (res, dp->children);
	  for (char* str: res)
	  {
	    if (isupper(*str))
	      cout<<endl;
	    cout<<str;
	  }
	  cout<<endl;
         }
        }
       } while (0);
     }
    }
  }
}
int main (int argsc, char **args)
{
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
    ShoP (dp->children, cont_b);
  } while (0);
 }
 return( 0 );
}
