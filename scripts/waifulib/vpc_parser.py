# It looks like shit, but I'm not particularly worried about such scripts.

import os
import re

token_list = [
	re.compile(r'&&'),
	re.compile(r'\|\|'),
	re.compile(r'\!'),
	re.compile(r'[a-zA-Z0-9_.]*')
]

match_statement = re.compile(r'\[.*\]')

def compute_statement(defines, statement):
    vars = {define.split('=')[0]: True for define in defines}

    original = statement
    statement = re.sub(r'[\[\]\s$]', '', statement)

    # Tokenize the statement.
    pattern = re.compile(r'&&|\|\||!|\(|\)|[A-Za-z0-9_]+')

    tokens = []
    pos = 0

    while pos < len(statement):
        match = pattern.match(statement, pos)

        if not match:
            raise ValueError(
                f"Invalid VPC token at position {pos}: "
                f"{statement[pos:]!r} in {original!r}"
            )

        tokens.append(match.group(0))
        pos = match.end()

    pos = 0

    def peek():
        return tokens[pos] if pos < len(tokens) else None

    def consume():
        nonlocal pos

        if pos >= len(tokens):
            raise ValueError(
                f"Unexpected end of VPC statement: {original!r}"
            )

        token = tokens[pos]
        pos += 1
        return token

    # Identifiers, constants and parenthesized expressions.
    def parse_primary():
        token = consume()

        if token == '(':
            value = parse_or()

            if consume() != ')':
                raise ValueError(
                    f"Expected ')' in {original!r}"
                )

            return value

        if token == '1':
            return True

        if token == '0':
            return False

        if re.fullmatch(r'[A-Za-z0-9_]+', token):
            return vars.get(token, False)

        raise ValueError(
            f"Unexpected token {token!r} in {original!r}"
        )

    # Logical NOT.
    def parse_not():
        if peek() == '!':
            consume()
            return not parse_not()

        return parse_primary()

    # Logical AND.
    def parse_and():
        value = parse_not()

        while peek() == '&&':
            consume()
            rhs = parse_not()
            value = value and rhs

        return value

    # Logical OR.
    def parse_or():
        value = parse_and()

        while peek() == '||':
            consume()
            rhs = parse_and()
            value = value or rhs

        return value

    result = parse_or()

    if pos != len(tokens):
        raise ValueError(
            f"Unexpected remaining tokens: "
            f"{tokens[pos:]} in {original!r}"
        )

    return result
	
def project_key(l):
	for k in l.keys():
		if '$Project' in k:
			return k

def fix_dos_path( path ):
	path = path.replace('\\', '/')
	p = path.split('/')

	filename = p[-1]
	find_path = '/'.join(p[0:len(p)-1])
	if find_path == '': find_path = './'
	else: find_path += '/'

	if not os.path.exists(find_path):
		return find_path+filename

	dirlist = os.listdir(find_path)
	for file in dirlist:
		if file == filename:
			return find_path+file
		elif file.lower() == filename.lower():
			return find_path+file
	return find_path+filename

def parse_vpcs( env ,vpcs, basedir ):
	back_path = os.path.abspath('.')
	os.chdir(env.SUBPROJECT_PATH[0])

	sources = []
	defines = []
	includes = []

	for vpc in vpcs:
		f=open(vpc, 'r').read().replace('\\\n', ';')

		re.sub(r'//.*', '', f)
		l = f.split('\n')

		iBrackets = 0

		next_br = False
		ret = {}
		cur_key = ''

		for i in l:
			if i == '': continue

			s = match_statement.search(i)
			if s and not compute_statement(env.DEFINES+defines, s.group(0)):
				continue

			if i.startswith('$') and iBrackets == 0:
				ret.update({i:[]})
				cur_key = i
				next_br = True
			elif i == '{':
				iBrackets += 1
				next_br = False
			elif i == '}':
				iBrackets -= 1
			elif iBrackets > 0:
				ret[cur_key].append(i)

			if next_br:
				next_br = False

		key = project_key(ret)
		l=ret[key]

		for i in l:
			if '-$File' in i and '.h"' not in i:
				for k in i.split(';'):
					k = k.replace('$SRCDIR', basedir)
					s = fix_dos_path(k.split('"')[1])

					for j in range(len(sources)):
						if sources[j] == s:
							del sources[j]
							break

			elif '$File' in i and '.h"' not in i:
				for j in i.split(';'):
					j = j.replace('$SRCDIR', basedir)
					s = fix_dos_path(j.split('"')[1])
					sources.append(s)

		for i in ret['$Configuration']:
			if '$PreprocessorDefinitions' in i:
				i = i.replace('$BASE', '')
				s = i.split('"')[1]
				s = re.split(';|,', s)
				for j in s:
					if j != '' and j not in defines:
						defines.append(j)
			if '$AdditionalIncludeDirectories' in i:
				i = i.replace('$BASE', '').replace('$SRCDIR', basedir)
				s = i.split('"')[1]
				s = re.split(';|,', s)
				for j in s:
					j = j.replace('\\','/')
					if j != '' and j not in includes:
						includes.append(j)
	os.chdir(back_path)

	return {'defines':defines, 'includes':includes, 'sources': sources}
