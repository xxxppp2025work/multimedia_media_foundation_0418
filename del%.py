import os

def iterbrowse(path):
    for home, dirs, files in os.walk(path):
        for filename in files:
            yield os.path.join(home, filename)


for fullname in iterbrowse("C:\\workspace\\histreamer_dev\\histreamer"):
    #fullname是绝对路径
    #print fullname
    filename = os.path.basename(fullname)
    if filename.endswith(".cpp"):
        print(filename)
        file = open(fullname, encoding='utf-8')
        for line in file.readlines():
            line = line.strip("\n")
            key = "PUBLIC_LOG"
            if key in line:
                print(line)
            else:
                continue
os.system("pause")
