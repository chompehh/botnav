#ifndef VSTR_SHORTCUT_H
#define VSTR_SHORTCUT_H

static inline int VstrShortcut_NameValid(const char *name)
{
	const unsigned char *p = (const unsigned char *)name;
	if (!p || !*p)
		return 0;
	for (; *p; ++p)
		if (!((*p >= 'a' && *p <= 'z') || (*p >= 'A' && *p <= 'Z') ||
			(*p >= '0' && *p <= '9') || *p == '_' || *p == '+' || *p == '-'))
			return 0;
	return 1;
}

static inline int VstrShortcut_ListContains(const char *list, const char *name)
{
	const char *p = list;
	if (!p || !VstrShortcut_NameValid(name))
		return 0;
	while (*p)
	{
		const char *n = name;
		while (*p == ' ' || *p == '\t' || *p == '\n' || *p == '\r')
			++p;
		while (*p && *p != ' ' && *p != '\t' && *p != '\n' && *p != '\r')
		{
			int a = (unsigned char)*p, b = (unsigned char)*n;
			if (a >= 'A' && a <= 'Z') a += 'a' - 'A';
			if (b >= 'A' && b <= 'Z') b += 'a' - 'A';
			if (!*n || a != b)
				break;
			++p;
			++n;
		}
		if (!*n && (!*p || *p == ' ' || *p == '\t' || *p == '\n' || *p == '\r'))
			return 1;
		while (*p && *p != ' ' && *p != '\t' && *p != '\n' && *p != '\r')
			++p;
	}
	return 0;
}

#endif
