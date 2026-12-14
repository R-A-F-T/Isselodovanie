    TSharedRef<SWidget> LessonCard(AAlderController* C){
        auto Body=SNew(SVerticalBox);
        struct FGuideCard {const TCHAR* Id; const TCHAR* Title; const TCHAR* Text; const TCHAR* K1;const TCHAR* S1;const TCHAR* K2;const TCHAR* S2;const TCHAR* K3;const TCHAR* S3;};
        static const FGuideCard Lessons[]={
            {TEXT("hockey"),TEXT("Хоккей во дворе"),TEXT("Подойдите к шайбе и повернитесь в сторону ворот. Красные атакуют на восток, синие на запад. Игра идёт до трёх голов."),TEXT("E"),TEXT("Удар по направлению взгляда."),TEXT("Удерживать E"),TEXT("Выберите мягкий пас или вбрасывание."),TEXT("После гола"),TEXT("Шайба возвращается в центр.")},
            {TEXT("tube"),TEXT("Ватрушка"),TEXT("У стоящей машины прицепите ватрушку. Один игрок садится за руль, второй подходит к тросу позади машины."),TEXT("E"),TEXT("Сесть в ватрушку или слезть."),TEXT("За рулём"),TEXT("Трогайтесь плавно. На кочках подбрасывает."),TEXT("Удерживать E"),TEXT("Снять пустую ватрушку на стоянке.")},
            {TEXT("drift"),TEXT("Лёд Песчаного"),TEXT("Старт у оранжевых стоек на востоке озера. Пройдите три круга по часовой стрелке. Очки даёт боковое скольжение внутри полосы."),TEXT("A   D"),TEXT("Поворачивать и ловить машину рулём."),TEXT("Пробел"),TEXT("Коротко потяните ручник на входе в поворот."),TEXT("Удерживать E"),TEXT("Выйти из заезда. Друзья вступают со своих машин.")},
            {TEXT("snowplough"),TEXT("Уборка снега"),TEXT("Отвал оставляет расчищенную полосу. Поднимите его для переезда к следующему двору."),TEXT("E"),TEXT("Наведитесь на рычаг в кабине."),TEXT("W"),TEXT("С опущенным отвалом поезжайте вперёд."),TEXT("P"),TEXT("Вызвать помощь, если застряли.")},
            {TEXT("minidv"),TEXT("Домашнее видео"),TEXT("Камера снимает короткие ролики без звука. После остановки они появятся в папке Saved/Clips."),TEXT("F6"),TEXT("Начать или закончить запись до 15 секунд."),TEXT("N"),TEXT("Сделать снимок в рамке камеры."),TEXT("K"),TEXT("Убрать камеру в телефоне.")},
            {TEXT("tennis"),TEXT("Настольный теннис"),TEXT("Начните с прямой подачи. Удерживайте левую кнопку и ведите ракетку навстречу мячу после отскока."),TEXT("ЛКМ"),TEXT("Подать или отбить. Взмах в сторону закрутит мяч."),TEXT("Взмах"),TEXT("Вверх — накат, вниз — подрезка. Скорость задаёт силу."),TEXT("A   D"),TEXT("Выберите угол. Очко появится после касания пола.")},
            {TEXT("car"),TEXT("За рулём"),TEXT("E на передней двери — открыть, ещё раз E — сесть. Посмотрите на панель или дверь. Наведите центр экрана на метку и нажмите E. Alt — взгляд вперёд. На стоянке удерживайте ЛКМ и ведите взглядом по запотевшему стеклу."),TEXT("W S · A D"),TEXT("Газ, тормоз, задний ход и руль. Пробел — ручник."),TEXT("Q · [ ]"),TEXT("Смена камеры и поворотники. H — сигнал. L — фары."),TEXT("Держать E"),TEXT("Все действия, включая трос и цепи. В гараже можно сменить летние шины на зимние.")},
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
            R->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(0,0,15,0)[SNew(SBox).WidthOverride(122)[Label(Key,14,Copper,true)]];
            R->AddSlot().FillWidth(1).VAlign(VAlign_Center)[Label(Value,14,Paper)];
            Add(Body,R,10);
        };
        KeyRow(Info->K1,Info->S1);KeyRow(Info->K2,Info->S2);KeyRow(Info->K3,Info->S3);
        Add(Body,Line(),10);
        auto Footer=SNew(SHorizontalBox);
        Append(Footer,Label(TEXT("F1   Повторить подсказку"),12,Aqua),true);
        Append(Footer,ActionKey(TEXT("E"),TEXT("Понятно"),[C]{C->ContinueLesson();},true));
        Add(Body,Footer);
        auto O=SNew(SOverlay);
        O->AddSlot()[SNew(SMenuShade).Wide(true)];
        O->AddSlot().HAlign(HAlign_Center).VAlign(VAlign_Center)[SNew(SBox).WidthOverride(590)[Body]];
        return O;
    }
    TSharedRef<SWidget> ActionWheel(AAlderController* C){
        ChoiceCodes.Reset();
        auto Body=SNew(SVerticalBox);
        auto Heading=SNew(SHorizontalBox);
        const FString Name=Str(C->Nearest,TEXT("name"));
        Append(Heading,Label(Name.IsEmpty()?TEXT("Действия"):Name,19,Paper,true),true);
        Append(Heading,PocketButton(KeyLegend(TEXT("Esc")),[C]{C->Back();}));
        Add(Body,Heading,3);
        Add(Body,Line(),7);
        // Keep a single reading order across mouse, digits and game state.
        auto Choice=[&](const FString& Text,int32 Code){
            if(ChoiceCodes.Num()>=8||Text.IsEmpty())return;
            const bool First=ChoiceCodes.IsEmpty();
            ChoiceCodes.Add(Code);
            auto RowWidget=SNew(SHorizontalBox);
            Append(RowWidget,KeyLegend(FString::FromInt(ChoiceCodes.Num()),First));
            Append(RowWidget,Label(Text,15,First?Copper:Paper,First),true);
            if(First)Append(RowWidget,Label(TEXT("E   /   Enter"),12,Copper));
            Add(Body,PocketButton(RowWidget,[C,Code]{C->WheelSelect(Code);},First,true,FMargin(12,8)),1);
        };
        const FString Target=Str(C->FocusTarget,TEXT("action"));
        const FString Use=C->HandHint();
        if(Target==TEXT("pickup"))Choice(Use,-7);
        if(C->FocusTarget)Choice(Str(C->FocusTarget,TEXT("label")),-3);
        if(!Str(C->FocusTarget,TEXT("closeAction")).IsEmpty())Choice(TEXT("Закрыть дверь"),-8);
        if(Target!=TEXT("pickup"))Choice(Use,-7);
        if(!Str(C->State,TEXT("held")).IsEmpty())Choice(TEXT("Освободить руки"),-4);
        // Keep the tap action first, then recovery and local winter activities.
        for(int Pass=0;Pass<3;++Pass)for(int32 I=0;I<C->Actions.Num()&&ChoiceCodes.Num()<7;++I){
            const auto Act=Obj(C->Actions[I]);
            const FString Id=Str(Act,TEXT("id"));
            const bool Local=Id.StartsWith(TEXT("winter-"))||Id.StartsWith(TEXT("rescue-"))||
                Id==TEXT("tow-ready")||Id==TEXT("tow");
            if(Pass!=(I==0?0:Local?1:2))continue;
            if(!Flag(Act,TEXT("enabled"))||(!Target.IsEmpty()&&
               (Id==Target||(Target==TEXT("seat")&&(Id==TEXT("enter-car")||Id==TEXT("exit-car"))))))continue;
            Choice(Str(Act,TEXT("label")),I);
        }
        if(!C->Actions.IsEmpty())Choice(TEXT("Все действия"),-2);
        Add(Body,Line(),7);
        auto Shortcuts=SNew(SHorizontalBox);
        Append(Shortcuts,ActionKey(TEXT("I"),TEXT("Вещи"),[C]{C->WheelSelect(-1);}),true);
        Append(Shortcuts,ActionKey(TEXT("M"),TEXT("Карта"),[C]{C->WheelSelect(-6);}),true);
        Append(Shortcuts,ActionKey(TEXT("K"),TEXT("Телефон"),[C]{C->WheelSelect(-5);}),true);
        Add(Body,Shortcuts,4);
        auto Layer=SNew(SOverlay);
        Layer->AddSlot()[Box(SNullWidget::NullWidget,RGB(5,9,12,100))];
        Layer->AddSlot().HAlign(HAlign_Center).VAlign(VAlign_Center)
            [SNew(SBox).WidthOverride(488)[SheetSurface(Body)]];
        return Layer;
    }
