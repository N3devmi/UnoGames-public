from pathlib import Path
import math, re, subprocess, sys
from reportlab.pdfgen.canvas import Canvas
from reportlab.lib.colors import HexColor
from reportlab.lib.pagesizes import A4
from reportlab.pdfbase import pdfmetrics
from reportlab.pdfbase.ttfonts import TTFont
from reportlab.lib.utils import simpleSplit
root = Path(__file__).resolve().parents[2]
out = root/'output/pdf'
out.mkdir(parents=True,exist_ok=True)
fonts=Path('C:/Windows/Fonts')
for f,name in [('R','segoeui'),('B','segoeuib'),('M','consola'),('MB','consolab')]:
    pdfmetrics.registerFont(TTFont(f, str(fonts/(name+'.ttf'))))
data=(root/'libraries/UnoPad/src/NewYearIcons.h').read_text(encoding='utf8')
bits=[int(s,16) for s in re.findall(r'0x[0-9a-f]{2}',data)]
assert len(bits)==256
W,H=A4
L=38
R=W-L
w=R-L
ink='#102E39'
teal='#00635E'
red='#992F32'
muted='#3D5A64'
pale='#E9F4F1'
lineColor='#C3D7D6'
white='#FFFFFF'
def init(name,title):
    global c
    c=Canvas(str(out/name),pagesize=A4,pageCompression=1)
    c.setTitle(title)
    c.setAuthor('UnoGames')
    c.setSubject('Командный новогодний квиз 2027')
def color(col): c.setFillColor(HexColor(col))
def rect(x,y,width,height,bg=teal,r=0):
    color(bg)
    c.roundRect(x,H-y-height,width,height,r,stroke=0,fill=1)
def line(x,y,x1,y1,col=lineColor,width=.65):
    c.setStrokeColor(HexColor(col))
    c.setLineWidth(width)
    c.line(x,H-y,x1,H-y1)
def label(x,y,s,size=11,font='R',col=ink,align='l',limit=None):
    s=str(s)
    color(col)
    c.setFont(font,size)
    width=pdfmetrics.stringWidth(s,font,size)
    if limit is not None and width>limit+.5: raise ValueError(('width',s,width,limit))
    if align=='c': x-=width/2
    if align=='r': x-=width
    if x<16 or x+width>W-16: raise ValueError(('edge',s,x,width))
    c.drawString(x,H-y,s)
def para(x,y,s,width=w,size=11.4,lead=16.5,col=ink,font='R',bottom=None):
    for text in simpleSplit(s,font,size,width):
        label(x,y,text,size,font,col,limit=width)
        y+=lead
    if bottom and y-lead>bottom: raise ValueError(('height',s,y-lead,bottom))
    return y
def icon(x,y,k,size,col=teal):
    # Ровно те же пиксели, что в прошивке, в векторном виде.
    a=size/16
    for i in range(16):
        ix=k*32+2*i
        row=(bits[ix]<<8)|bits[ix+1]
        for j in range(16):
            if row & (0x8000>>j): rect(x+j*a,y+i*a,a+.08,a+.08,col)
def head(i,n,title,role='РУКОВОДСТВО УЧАСТНИКА'):
    icon(L,27,5,17)
    label(L+26,41,'НГ / 2027',13,'MB',teal)
    label(R,41,role,10,'B',muted,'r')
    line(L,55,R,55,teal,1.5)
    label(L,92,title,25,'B',ink,limit=w)
    line(L,796,R,796)
    label(L,814,'СИСТЕМА ЗАПУСКА НОВОГО ГОДА',9,'B',teal)
    label(R,814,f'{i:02} / {n:02}',10,'MB',muted,'r')
def sub(y,title,num=None):
    x=L
    if num is not None:
        rect(x,y-15,27,20,teal,3)
        label(x+13.5,y,('%02d'%num),13,'MB',white,'c')
        x+=38
    label(x,y,title,15,'B',teal,limit=R-x)
def table(y,widths,rows,rowh=24,icons=None,align=(),size=11):
    assert abs(sum(widths)-w)<.1
    for i,row in enumerate(rows):
        top=y+i*rowh
        if not i or i%2==1: rect(L,top,w,rowh,pale if i else teal)
        x=L
        for j,(width,val) in enumerate(zip(widths,row)):
            middle=j in align
            x0=x+width/2 if middle else x+11
            if icons is not None and i>0 and j==0:
                icon(x+10,top+(rowh-15)/2,icons[i-1],15,ink)
                x0=x+35
            key = val in ('←','→','↓','ОК')
            fontSize = (13 if val=='ОК' else 16) if key else (size if i else size-.6)
            label(x0,top+rowh/2+fontSize*.32,val,fontSize,'B' if key or j==0 or not i else 'R',
                  ink if i else white,'c' if middle else 'l',width-12 if middle else width-20)
            x+=width
    end=y+rowh*len(rows)
    line(L,end,R,end)
    return end
def note(y,h,title,body):
    rect(L,y,w,h,'#FCF2EC',5)
    rect(L,y,3,h,red,1)
    label(L+15,y+22,title,12,'B',red)
    para(L+15,y+41,body,w-30,11,15,ink,bottom=y+h-7)
def step(n,y,s,end):
    label(L+10,y,str(n),13,'MB',red,'c')
    para(L+29,y,s,w-29,11.4,16.5,bottom=end)
init('Manual-2027.pdf','Система запуска Нового года 2027. Руководство участника')
head(1,2,'Система запуска Нового года')
para(L,118,'Оператор видит экран и описывает задание. Команда находит подходящие правила и диктует кнопки по порядку. Называйте их «влево», «вправо», «ОК» и «вниз». Ошибки сокращают время. Специальные правила имеют приоритет над общими.',bottom=155)
sub(184,'Протокол полуночи',1)
para(L,208,'Если число четырёхзначное, сложите его цифры. При чётной сумме выберите ОК, при нечётной — ↓. Со звездой нажмите эту кнопку четыре раза, с другим символом — три. Затем выполните служебную команду (05) и обработайте контрольную цифру (03).',bottom=250)
sub(280,'Таблица графических обозначений',2)
table(295,[205,142,w-347],[('Символ','Кнопка','Коэффициент'),('Звезда','←','2'),('Круг','→','3'),('Треугольник','ОК','4'),('Ромб','↓','1')],23,[0,2,3,4],(1,2))
para(L,431,'Если на экране только символ, нажмите его кнопку один раз. Если рядом обычное кодовое слово и однозначное число, найдите кнопку слова в реестре (07). Нажмите её столько раз, сколько указывает коэффициент символа. При знаке «!» действует правило 06.',bottom=490)
sub(513,'Контрольная цифра',3)
para(L,537,'Только для четырёхзначного числа. Если последняя цифра больше пяти, нажмите → два раза. Если она от нуля до пяти включительно, нажмите ↓ один раз.',bottom=570)
sub(591,'Числовые команды',4)
table(606,[141,128,w-269],[('Диапазон','Кнопка','Сколько раз нажать'),('1–3','←','Значение числа'),('4–6','ОК','Число минус 3'),('7–9','→','Число минус 4'),('10–12','↓','Число минус 8')],22,align=(1,))
para(L,738,'Если показано только число из таблицы, выполните его команду. Если есть также обычное слово и символ, сначала выполните команду слова, затем числовую. При знаке «!» вместо этих действий примените правило 06.',bottom=782)
c.showPage()
head(2,2,'Слова и специальные команды')
sub(134,'Служебные команды',5)
para(L,158,'В протоколе полуночи выполните служебную команду после основной части (01) и до обработки контрольной цифры (03).',bottom=183)
table(193,[184,w-184],[('Слово','Действие'),('ПОЛНОЧЬ','Нажмите ← два раза'),('КУРАНТЫ','Нажмите ОК два раза')],25)
sub(308,'Специальный режим',6)
rect(R-32,289,32,28,red,4)
label(R-16,310,'!',19,'B',white,'c')
para(L,334,'Знак «!» заменяет обычную обработку слова и числа. Выполните четыре действия.',bottom=352)
step(1,364,'Найдите слово в реестре (07). При нечётном числе возьмите кнопку из этой строки. При чётном числе возьмите кнопку из следующей строки. После «ПОДАРОК» вернитесь к «СНЕГ».',400)
step(2,416,'Если на экране ромб, нажмите выбранную кнопку три раза. При любом другом символе нажмите её два раза.',444)
step(3,460,'При чётном числе дважды нажмите ↓, при нечётном — дважды →.',480)
step(4,489,'Для завершения команды один раз нажмите ←.',512)
sub(534,'Реестр кодовых слов',7)
table(550,[184,w-184],[('Кодовое слово','Кнопка'),('СНЕГ','←'),('ЁЛКА','→'),('МОРОЗ','ОК'),('ПОДАРОК','↓')],23)
para(L,687,'Обычно количество нажатий задаёт коэффициент символа из таблицы 02. Если видите «!», используйте только порядок специального режима (06).',bottom=714)
note(726,55,'Перед вводом','В шифре ОК и ↓ входят в ответ. Каждую кнопку нажимайте отдельно.')
c.showPage()
c.save()

init('Organizer-2027.pdf','Новогодний квиз 2027. Инструкция и протокол организатора')
def boss(i,title):
    head(i,3,title,'ДЛЯ ОРГАНИЗАТОРА')
boss(1,'Как провести квиз')
para(L,118,'Распечатайте руководство с двух сторон листа А4. Откройте «Настройки», выберите «Тест кнопок» и проверьте, что кнопки соответствуют схеме.',bottom=145)
# Вид сверху. Центральный экран и 4 клавиши по фотографии устройства.
rect(L,154,w,120,'#EAF1F2',9)
rect(L+144,164,217,100,ink,6)
rect(L+150,170,205,88,'#E1E9CA',2)
# Берём изображение меню с дисплея эмулятора после запуска прошивки.
menu = subprocess.check_output(['node', '-e', """
const {Uno} = require('./sim/uno.cjs');
const board = new Uno(require('fs').readFileSync('output/Arcade.ino.hex','utf8'),2.315);
board.run(1650);
process.stdout.write(board.display.ram);
"""], cwd=root)
assert len(menu) == 128*64//8 and menu[11*16:12*16] == bytes([255])*16
pixel = 1.31
color(ink)
for y in range(64):
    for x in range(128):
        if menu[y*16+x//8] & (128 >> (x%8)):
            c.rect(L+252.5+(x-64)*pixel,H-214+(31-y)*pixel,pixel+.04,pixel+.04,stroke=0,fill=1)
def button(x,y,k,action,yellow):
    c.setLineWidth(1.1)
    c.setStrokeColor(HexColor(ink))
    color('#F3D262' if yellow else '#6BC49C')
    c.circle(x,H-y,16,fill=1,stroke=1)
    label(x,y+5,k,13 if k=='ОК' else 19,'B',ink,'c')
    if x<W/2: label(x,y+34,action,10,'B',ink,'c')
    else:
        label(x+24,y+4,action,10,'B')

button(L+41,208,'←','Влево',True)
button(L+100,208,'→','Вправо',False)
button(L+400,189,'ОК','Выбор',False)
button(L+400,239,'↓','Вниз',True)
sub(306,'Перед стартом')
para(L,330,'Откройте «Дешифратор» или «Память». Нажмите ОК, выберите «Турнир» и снова нажмите ОК. Для разминки выберите «Тренировка». В турнире задания одинаковы у всех команд, в тренировке они меняются. Отпустите кнопку. На приветствии любое новое нажатие запускает общий таймер.',bottom=386)
sub(416,'Дешифратор')
label(R,416,'180 СЕКУНД    /    ШТРАФ 10 С',10,'B',red,'r')
para(L,440,'Экран видит один оператор. Он описывает все знаки, остальные игроки ищут правила в руководстве и диктуют комбинацию. Оператор нажимает кнопки по одной. Проверка автоматическая. При ошибке введите комбинацию с начала для того же шифра.',bottom=485)
sub(518,'Память')
label(R,518,'120 СЕКУНД    /    ШТРАФ 5 С',10,'B',red,'r')
para(L,542,'Запомните ряд слева направо. Для 3, 4, 5, 6 и 7 значков отведено 6, 5, 4, 4 и 3 секунды соответственно. Во время показа ввод закрыт. После ошибки появится новый ряд той же длины.',bottom=579)
for j,name in enumerate(['Звезда','Вишня','Круг','Треугольник','Ромб','Снежинка','Ёлка','Подарок']):
    x=L+w*(j+.5)/8
    icon(x-11,598,j,22,ink)
    label(x,636,name,9.3,'R',muted,'c')
para(L,664,'Выбор начинается со звезды. Кнопки ← и → листают значки по кругу. ОК добавляет выбранный значок, ↓ стирает последний. После заполнения ряда приставка сама сверяет ответ.',bottom=695)
note(713,68,'После каждой игры','Перепишите результат. Отпустите кнопки и зажмите ← и ↓ на 3 секунды. Откроется главное меню. Во время игры выход заблокирован.')
c.showPage()
boss(2,'Протокол результатов')
para(L,120,'Каждый пройденный этап даёт 100 баллов. Только за все пять этапов начисляется бонус. Умножьте остаток времени на 100, разделите на исходное время и отбросьте дробную часть. Приставка уже учла штрафы и посчитала баллы.',bottom=164)
rect(L,182,w,51,pale,5)
label(L+14,203,'Пример для «Дешифратора»',11,'B',teal)
label(L+14,221,'5 этапов, осталось 72 из 180 секунд. Итог — 500 + 40 = 540 баллов.',11,'R',ink)
para(L,257,'У каждой игры максимум 600 баллов. Сложите баллы и ошибки за обе игры отдельно. При равной сумме баллов выигрывает команда с меньшим общим числом ошибок.',bottom=288)
label(L,311,'Дата',10.5,'B',muted)
line(L+32,312,L+170,312,muted)
label(L+218,311,'Ведущий',10.5,'B',muted)
line(L+274,312,R,312,muted)
widths=[113,48,42,50,48,42,50,66,60]
scale=w/sum(widths)
widths=[v*scale for v in widths]
xs=[L]
for width in widths: xs.append(xs[-1]+width)
y=333
rh=32
rect(L,y,w,26,teal)
for a,b,word in [(0,1,'Команда'),(1,4,'Дешифратор'),(4,7,'Память'),(7,9,'Всего')]:
    label((xs[a]+xs[b])/2,y+17,word,10.6,'B',white,'c')
    if a:line(xs[a],y,xs[a],y+26,white,.6)
rect(L,y+26,w,23,pale)
for j,name in enumerate(['Название','Остаток','Ошибки','Баллы','Остаток','Ошибки','Баллы','Ошибки','Баллы']):
    label((xs[j]+xs[j+1])/2,y+41,name,9.1,'B',ink,'c',widths[j]-2)
y+=49
for i in range(12):
    if i%2: rect(L,y+i*rh,w,rh,'#F7FAFA')
    label(L+6,y+i*rh+19,i+1,9.5,'M',muted)
    line(L,y+i*rh,R,y+i*rh)
for i,x in enumerate(xs):
    line(x,y-23,x,y+12*rh,muted if i in (0,1,4,7,9) else lineColor,.72)
line(L,y+12*rh,R,y+12*rh,muted,.72)
label(L,785,'Остаток записывайте в минутах и секундах. Переносите баллы с экрана без округления.',9.8,'R',muted)
c.showPage()
boss(3,'Приставка и прошивка')
para(L,117,'В главном меню выберите «Память», «Дешифратор», «Найди пары», «Динозавр» или «Настройки». Во время игры компьютер и интернет не нужны.',bottom=147)
sub(174,'Подключение этой сборки')
table(189,[138, w-138],[
    ('Arduino Uno R3','Назначение'),
    ('D7, D6, D4, D5','По умолчанию ←, →, ОК и ↓ соответственно. Второй контакт на GND.'),
    ('D10, D11, D13','Экран ST7920, 128 × 64. CS, DATA и CLK аппаратного SPI.'),
    ('A0','Используется для начального значения генератора в тренировке.')
],23,size=10.4)
para(L,304,'Кнопки работают в режиме INPUT_PULLUP. Подсветка и звук в играх не управляются. Используйте питание и подключение готовой приставки.',bottom=338)
sub(369,'Установка на Uno R3 с ATmega328P')
step(1,393,'Откройте simulator.html в браузере. Кнопкам ←, → и ↓ соответствуют те же стрелки на клавиатуре. Для ОК нажимайте ↑ или пробел.',419)
step(2,440,'Для записи готового HEX подключите приставку по USB. В Arduino CLI выберите порт командой arduino-cli board list. В папке с HEX выполните команду ниже, заменив COM9 на свой порт. Запись заменит предыдущую прошивку.',481)
rect(L,494,w,27,pale,4)
label(L+10,512,'arduino-cli upload -b arduino:avr:uno -p COM9 --input-file Arcade.ino.hex --verify',10.5,'MB',ink,limit=w-18)
step(3,545,'Если используете Arduino IDE, откройте Arcade/Arcade.ino. Выберите плату Arduino Uno, укажите её порт и нажмите «Загрузить». Все нужные библиотеки находятся в папке Arcade/src.',586)
sub(619,'Настройки и проверка')
para(L,642,'Откройте «Настройки» и выберите «Настройка кнопок». Нажмите и отпустите по очереди ←, →, ОК и ↓. Проверьте номера и нажмите ОК для записи, ↓ для повтора или ← для отмены. Если кнопки перепутаны, зажмите любые две при включении и отпустите их по подсказке.',size=10.9,lead=15.3,bottom=696)
note(710,70,'До начала турнира','Проверьте на приставке все четыре кнопки, читаемость семи значков и ход таймера. На экране результата удерживайте ← и ↓ три секунды для выхода в меню.')
c.showPage()
c.save()

