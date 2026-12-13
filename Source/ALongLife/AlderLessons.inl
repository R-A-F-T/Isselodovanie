    TSharedRef<SWidget> LessonCard(AAlderController* C){
        auto Body=SNew(SVerticalBox);
        struct FGuideCard {const TCHAR* Id; const TCHAR* Title; const TCHAR* Text; const TCHAR* K1;const TCHAR* S1;const TCHAR* K2;const TCHAR* S2;const TCHAR* K3;const TCHAR* S3;};
        static const FGuideCard Lessons[]={
            {TEXT("tennis"),TEXT("Настольный теннис"),TEXT("Начните с прямой подачи. Удерживайте левую кнопку и ведите ракетку навстречу мячу после отскока."),TEXT("ЛКМ"),TEXT("Подать или отбить. Взмах в сторону закрутит мяч."),TEXT("Мышь ↑ ↓"),TEXT("Вверх — накат, вниз — подрезка. Скорость задаёт силу."),TEXT("A   D"),TEXT("Выберите угол. Очко появится после касания пола.")},
            {TEXT("car"),TEXT("За рулём"),TEXT("Посмотрите на панель. У доступной кнопки появится маленькое кольцо. Нажмите на неё мышью."),TEXT("W S · A D"),TEXT("Газ, тормоз, задний ход и руль. Пробел — ручник."),TEXT("Q · [ ]"),TEXT("Смена камеры и поворотники. H — сигнал. L — фары."),TEXT("Держать E"),TEXT("Выйти, открыть салон или выбрать настройку машины.")},
            {TEXT("fish"),TEXT("Рыбалка"),TEXT("Направьте удочку на воду и выберите силу заброса по шкале. Наблюдайте за поплавком."),TEXT("ЛКМ"),TEXT("Забросьте. Когда клюнет, нажмите ещё раз."),TEXT("ЛКМ · пауза"),TEXT("Подматывайте короткими нажатиями. Ослабляйте леску до красной зоны."),TEXT("Улов"),TEXT("Запеките рыбу на мангале или сварите уху.")},
            {TEXT("boat"),TEXT("На озере"),TEXT("В лодке два места. Рыбачить можно с пассажирского места и с места водителя."),TEXT("W S · A D"),TEXT("Тяга и руль. Сбрасывайте скорость перед поворотом."),TEXT("Держать E"),TEXT("Поставьте лодку на якорь и выберите удочку."),TEXT("Причал"),TEXT("Выберите возврат к причалу, затем выйдите на настил.")},
            {TEXT("pool"),TEXT("Бильярд"),TEXT("Направьте линию от битка на цветной шар. Если попали в лузу, ход остаётся за вами."),TEXT("A   D"),TEXT("Короткие нажатия помогают точнее выставить угол."),TEXT("W   S"),TEXT("Отрегулируйте силу удара."),TEXT("E"),TEXT("Ударьте. Следующий ход начнётся, когда шары остановятся.")},
            {TEXT("club"),TEXT("Вечер за столом"),TEXT("Друг может занять свободный стул. До этого вторым игроком будет компьютер."),TEXT("E"),TEXT("Покажите карты или костяшки."),TEXT("ЛКМ"),TEXT("Выберите допустимый ход. Следите за козырем или краями цепочки."),TEXT("Esc"),TEXT("Свернуть руку. Чтобы прекратить игру, выберите «Встать из-за стола».")},
            {TEXT("grill"),TEXT("У мангала"),TEXT("Дайте углям прогреть первую сторону, затем переверните шампуры. Время подскажет подпись у мангала."),TEXT("E"),TEXT("Выложить, перевернуть и снять блюдо."),TEXT("Держать E"),TEXT("Выберите рыбу, если принесли её с озера."),TEXT("Tab"),TEXT("Возьмите готовое блюдо. Нажмите E, чтобы съесть.")},
            {TEXT("water"),TEXT("Из бани во двор"),TEXT("Бассейн продолжается снаружи. За стеной открывается вид на двор и беседку."),TEXT("WASD"),TEXT("Плывите по направлению взгляда."),TEXT("E"),TEXT("Подплывите к лестнице, чтобы вылезти."),TEXT("Балкон"),TEXT("Поднимитесь по наружной лестнице и подойдите к краю.")},
            {TEXT("steam"),TEXT("В парилке"),TEXT("Поддайте пару на камни и устройтесь на полке. В предбаннике есть ведро холодной воды."),TEXT("E"),TEXT("Сесть или встать со свободными руками."),TEXT("Держать E"),TEXT("Выбрать действие, пока в руке напиток."),TEXT("Во дворе"),TEXT("Можно зайти в бассейн, развести костёр и приготовить ужин.")},
            {TEXT("outdoor"),TEXT("Пикник"),TEXT("Найдите свободную площадку на суше. Вход в палатку и место у огня должны быть свободны."),TEXT("K"),TEXT("Разверните свой лагерь через телефон."),TEXT("E"),TEXT("Подойдите к стулу или мангалу и выберите действие."),TEXT("Держать E"),TEXT("У кресла выберите «Свернуть лагерь» перед поездкой.")},
            {TEXT("soccer"),TEXT("Футбол во дворе"),TEXT("Счёт общий для всех во дворе. Подойдите к мячу и посмотрите в сторону ворот."),TEXT("E"),TEXT("Ударить, когда мяч не дальше полутора метров."),TEXT("Держать E"),TEXT("Выбрать низкий пас или навес."),TEXT("После гола"),TEXT("Дождитесь, пока мяч вернётся в центр.")},
            {TEXT("basket"),TEXT("Стритбол"),TEXT("Подберите мяч на площадке. Перемещайтесь с ним и выберите точку броска."),TEXT("E"),TEXT("Подобрать мяч. Второе нажатие — бросок."),TEXT("Держать E"),TEXT("Передать мяч другу."),TEXT("Счёт"),TEXT("За дальний бросок дают три очка, за ближний — два.")},
            {TEXT("alley"),TEXT("Боулинг"),TEXT("Игра длится пять фреймов. Каждая сбитая кегля приносит очко."),TEXT("A   D"),TEXT("Сместите шар относительно центра дорожки."),TEXT("E"),TEXT("Бросьте шар и дождитесь остановки."),TEXT("Держать E"),TEXT("Завершить игру и уступить дорожку.")},
            {TEXT("arcade"),TEXT("Автоматы в ДК"),TEXT("На каждом автомате свой способ набрать очки. Результат видят друзья."),TEXT("Огонёк"),TEXT("Нажимайте E, когда огонёк попадёт в центр."),TEXT("Дуэт"),TEXT("Повторяйте появляющуюся комбинацию A и D."),TEXT("Держать E"),TEXT("Отойти от автомата.")},
            {TEXT("beach"),TEXT("Пляж «Чайка»"),TEXT("Прокат и вышка открыты летом. На матрасе можно отдохнуть на воде."),TEXT("WASD"),TEXT("Двигайтесь по озеру. У берега сбросьте ход."),TEXT("Вышка"),TEXT("После подъёма нажмите E, чтобы прыгнуть."),TEXT("E"),TEXT("Вернуться к берегу после купания или поездки.")},
            {TEXT("race"),TEXT("Заезд на 402 метра"),TEXT("Займите полосу у старта. Второй участник может присоединиться до конца отсчёта."),TEXT("E"),TEXT("Заявиться на заезд. Дождитесь сигнала."),TEXT("W"),TEXT("Разгон после сигнала. Ранний старт — фальстарт."),TEXT("Финиш"),TEXT("Сравните время и скорость. E — закончить заезд.")},
            {TEXT("playground"),TEXT("Отдых с друзьями"),TEXT("Подойдите к месту игры. Короткая подсказка внизу меняется вместе с доступными действиями."),TEXT("E"),TEXT("Выполнить показанное действие."),TEXT("Держать E"),TEXT("Посмотреть все варианты или выйти из занятия."),TEXT("M"),TEXT("Найти другое развлечение и проложить маршрут.")}
        };
        const auto* Info=&Lessons[0];
        for(const auto& Entry:Lessons)if(C->Lesson==Entry.Id){Info=&Entry;break;}
        Add(Body,Label(TEXT("А-310     /     ПЕРВЫЙ РАЗ"),12,Aqua,true));
        Add(Body,Label(Info->Title,28,Paper,true),6);
        Add(Body,Label(Info->Text,15,Muted),9);Add(Body,Line(),6);
        auto KeyRow=[&](const TCHAR* Key,const TCHAR* Value){
            auto R=SNew(SHorizontalBox);
            R->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(0,0,15,0)[SNew(SBox).WidthOverride(126)[Box(Label(Key,13,Copper,true),RGB(55,49,40),FMargin(9,8))]];
            R->AddSlot().FillWidth(1).VAlign(VAlign_Center)[Label(Value,14,Paper)];
            Add(Body,R,5);
        };
        KeyRow(Info->K1,Info->S1);KeyRow(Info->K2,Info->S2);KeyRow(Info->K3,Info->S3);
        Add(Body,Line(),10);
        auto Footer=SNew(SHorizontalBox);
        Append(Footer,Label(TEXT("F1   Повторить подсказку"),12,Aqua),true);
        Append(Footer,Button(TEXT("Понятно    E"),[C]{C->ContinueLesson();},true));
        Add(Body,Footer);
        auto O=SNew(SOverlay);
        O->AddSlot()[Box(SNullWidget::NullWidget,RGB(4,8,11,166))];
        O->AddSlot().HAlign(HAlign_Center).VAlign(VAlign_Center)[SNew(SBox).WidthOverride(590)[Box(Body,PanelInk,FMargin(28,22))]];
        return O;
    }
    TSharedRef<SWidget> ActionWheel(AAlderController* C){
        auto O=SNew(SOverlay);
        O->AddSlot()[Box(SNullWidget::NullWidget,RGB(5,9,12,134))];
        auto Wheel=SNew(SOverlay);
        O->AddSlot().HAlign(HAlign_Center).VAlign(VAlign_Center)[SNew(SBox).WidthOverride(820).HeightOverride(540)[Wheel]];
        auto Centre=SNew(SVerticalBox);
        Add(Centre,Label(TEXT("ДЕЙСТВИЯ"),11,Aqua,true),3);
        const auto Caption=Str(C->Nearest,TEXT("name"));
        Add(Centre,Label(Caption.IsEmpty()?TEXT("Рядом"):Caption,18,Paper,true));
        Add(Centre,Button(C->Actions.IsEmpty()?TEXT("Закрыть   Esc"):TEXT("Все действия"),[C]{if(C->Actions.IsEmpty())C->Back();else C->WheelSelect(-2);},true),4);
        Wheel->AddSlot().HAlign(HAlign_Center).VAlign(VAlign_Center)[SNew(SBox).WidthOverride(205)[Box(Centre,PanelInk,FMargin(14))]];
        int32 Index=0;
        auto Choice=[&](const FString& Text,int32 Code,bool Active=true){
            if(Index>=8)return;
            const double Phi=PI*.25*Index++;
            const float X=308.f+float(292.*FMath::Sin(Phi)),Y=235.f-float(209.*FMath::Cos(Phi));
            Wheel->AddSlot().HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(X,Y,0,0)
                [SNew(SBox).WidthOverride(204).HeightOverride(70)
                    [Button(Text,[C,Code]{C->WheelSelect(Code);},false,Active)]];
        };
        if(C->FocusTarget)Choice(Str(C->FocusTarget,TEXT("label")),-3);
        const FString Use=C->HandHint();
        if(!Use.IsEmpty())Choice(Use,-7);
        if(!Str(C->State,TEXT("held")).IsEmpty())Choice(TEXT("Освободить руки"),-4);
        for(int32 I=0;I<C->Actions.Num()&&Index<6;++I){
            const auto Act=Obj(C->Actions[I]);
            Choice(Str(Act,TEXT("label")),I,Flag(Act,TEXT("enabled")));
        }
        Choice(TEXT("Инвентарь"),-1);
        Choice(TEXT("Куда поехать?"),-6);
        Choice(TEXT("Телефон"),-5);
        return O;
    }
