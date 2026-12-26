import subprocess, os; os.environ.setdefault("ASK_DRY","1"); os.environ.setdefault("ASK_FILES","/home/claude/orbit/src/files/ask")
T='''how do i install firefox|Firefox comes
how can I install an app|Open the Store and search
i want to remove a program|Store, Installed
apt install vlc doesnt work|own package system
how do i change my wallpaper|Settings, Look shows the pictures
make everything bigger|Size of everything
text is too small|Size of everything
how do i take a screenshot|Print takes
my internet is not working|Click the clock to see
there is no sound|Click the clock: the volume
how to unzip a file|double click unpacks
extract tar.gz|double click unpacks
what does chmod do|chmod says who
explain tar -xzf file.tar.gz|tar packs folders
what is grep|grep finds lines
explain ps aux | grep firefox|ps shows running
how do i delete a folder in terminal|rm FILE deletes
permission denied when i run my script|You may not do that
command not found|The program is not here
how do i copy from windows to vatra|Shared Clipboard
shared folder with windows|Shared Folder Settings
how to set a password|Settings, System, Password
i forgot my password|The desktop has no way
turn off the computer|Super and Escape
how do i restart|Super and Escape
dark theme|Settings, Look, Theme
change accent color to blue|Accent has eight
how do i move the taskbar to the bottom|Settings, Bar
change keyboard to albanian|Keyboard. Choose a Second
wifi|Not in this version
connect bluetooth headphones|Not in this version
how do i print|Not in this version
can i play steam games|There is no 3D
run an exe file|Programs for Windows
update vatra|Renew has a card
go back to the previous version|Every change of the system
open a program when the computer starts|Start with the desktop
change default browser|What opens what
my app is frozen|Monitor, Programs
how do I kill a process|Monitor, Programs
mouse is too slow|has the speed
left handed mouse|has the speed
where is the task manager|Monitor, Programs
how do i change the resolution|the screen follows
split two windows side by side|fills a half
what is a workspace|Super and a number goes
restore deleted file|Trash. Choose the file
show hidden files|Show hidden files
find a file|Ctrl and F
reset all settings|All settings
what is my ip|address on the network
how much disk space is left|are free
how much ram do i have|are free
what time is it|It is
what version is this|This is
is python3 installed|python3 is
12*3.5|42
what is 15% of 80|?
how to exit vim|:q!
static ip|Address and name servers
change dns|Address and name servers
who are you|I know Vatra
what is fillo|Fillo is a programming
write python code|Get Python
how do i use git|git keeps every
edit /etc/hosts|Open it in the Editor
chatgpt|language model
what is the capital of france|That I do not know
how do i cook rice|That I do not know
who won the world cup|That I do not know
thanks|You are welcome
pershendetje|Hello
scroll faster with the wheel|has the speed
change volume of firefox only|One by one
make my own keyboard shortcut|Another one
rename a file in terminal|mv does both
download file from terminal|curl -LO
ls|ls shows
how do i see what is using memory|largest just now
how do i list files|?
systemctl restart network|?
how do i make a new folder|mkdir NAME
make text file|?
watch youtube|Use the web page
open a pdf|Evince
word document|LibreOffice
clock shows wrong time|Time zone for the place
screen is black after changing size|?
cursor is too small|Size of the pointer
how to close a window|Double click on the title
full screen|Double click on the title
how do I use the terminal|Super and Enter
cheat sheet|ls shows what
where are my screenshots|Print takes
delete everything and start again|For the settings
how do i save power|Motion
change font|Letters shows
how do i pin firefox to the bar|Right click on a program'''.split('\n')
ok=bad=0
for l in T:
    q,w=l.rsplit('|',1); r=subprocess.run(['/tmp/ask',q],capture_output=True,text=True).stdout
    if w=='?': print('LOOK ',q,'->',r[:150].replace('\n',' / ')); continue
    if w in ' '.join(r.split()): ok+=1
    else: bad+=1; print('BAD  ',q,'| want',w,'| got',' '.join(r.split())[:140])
print(ok,'right',bad,'wrong')
