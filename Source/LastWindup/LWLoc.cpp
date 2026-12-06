#include "LWLoc.h"

namespace
{
	int32 GLang = 0;

	struct FLWRow
	{
		const TCHAR* Key;
		const TCHAR* Ru;
		const TCHAR* Kk;
		const TCHAR* En;
	};

	const FLWRow GRows[] = {
		{ TEXT("poster_top"), TEXT("СЕГОДНЯ И ТОЛЬКО В РОЖДЕСТВЕНСКУЮ НОЧЬ"), TEXT("БҮГІН, ТЕК РОЖДЕСТВО ТҮНІНДЕ"), TEXT("TONIGHT ONLY, ON CHRISTMAS NIGHT") },
		{ TEXT("title1"), TEXT("ЩЕЛКУНЧИК"), TEXT("ЩЕЛКУНЧИК"), TEXT("THE NUTCRACKER") },
		{ TEXT("title2"), TEXT("ПОСЛЕДНИЙ ЗАВОД"), TEXT("СОҢҒЫ БҰРАУ"), TEXT("LAST WIND-UP") },
		{ TEXT("poster_sub"), TEXT("Представление в одном действии со стрельбой"), TEXT("Атыспен өтетін бір актілі қойылым"), TEXT("A show in one act, with gunfire") },
		{ TEXT("cast1"), TEXT("Щелкунчик — вы"), TEXT("Щелкунчик — өзіңіз"), TEXT("The Nutcracker — you") },
		{ TEXT("cast2"), TEXT("Труппа Мышиного короля — барабанщики и капельдинер"), TEXT("Тышқан патшасының труппасы — дабылшылар мен капельдинер"),
			TEXT("The Mouse King's company — drummers and an usher") },
		{ TEXT("cast3"), TEXT("Снег — в каждой сцене"), TEXT("Қар — әр сахнада"), TEXT("Snow — in every scene") },
		{ TEXT("play"), TEXT("ИГРАТЬ"), TEXT("ОЙНАУ"), TEXT("PLAY") },
		{ TEXT("quit"), TEXT("Выход"), TEXT("Шығу"), TEXT("Quit") },
		{ TEXT("controls"), TEXT("WASD — ход · мышь — прицел · левая кнопка — выстрел · пробел — прыжок · Esc — пауза и настройки"),
			TEXT("WASD — жүру · тінтуір — көздеу · сол жақ батырма — ату · бос орын — секіру · Esc — үзіліс және баптаулар"),
			TEXT("WASD — move · mouse — aim · left button — fire · space — jump · Esc — pause and settings") },

		{ TEXT("obj_clock"), TEXT("Заведи сценические часы"), TEXT("Сахна сағатын бұра"), TEXT("Wind the stage clock") },
		{ TEXT("obj_stage"), TEXT("Сцену заняли снеговики. Расчисти её"), TEXT("Сахнаны аққалалар басып алды. Тазарт"), TEXT("Snowmen hold the stage. Clear it") },
		{ TEXT("obj_bridge"), TEXT("Кулиса уехала. Поднимись на мостик к часам"), TEXT("Қанатша ашылды. Көпірмен сағатқа көтеріл"),
			TEXT("The wing has rolled away. Take the bridge up to the clock") },
		{ TEXT("obj_wind"), TEXT("Заводи часы: три выстрела в защёлку механизма"), TEXT("Сағатты бұра: механизм ысырмасына үш оқ"),
			TEXT("Wind the clock: three shots at the latch on the works") },
		{ TEXT("hint_latch"), TEXT("Стреляй в красную защёлку"), TEXT("Қызыл ысырмаға ат"), TEXT("Shoot the red latch") },

		{ TEXT("lose_title"), TEXT("СПЕКТАКЛЬ СОРВАН"), TEXT("ҚОЙЫЛЫМ ҮЗІЛДІ"), TEXT("THE SHOW IS OFF") },
		{ TEXT("cause_drummer"), TEXT("Щелкунчика сбил снежок. Барабанщик бросает, когда поднимает палочки, — стреляй в него первым."),
			TEXT("Щелкунчикті қар кесегі құлатты. Дабылшы таяқшаларын көтергенде лақтырады — алдымен соны ат."),
			TEXT("A snowball brought the Nutcracker down. A drummer throws when his sticks go up — shoot him first.") },
		{ TEXT("cause_usher"), TEXT("Щелкунчика снёс капельдинер. Перед рывком он опускает голову — уходи в сторону, лучше по сухим доскам."),
			TEXT("Щелкунчикті капельдинер қағып кетті. Ол ұмтылар алдында басын иеді — шетке, құрғақ тақтайға кет."),
			TEXT("The usher ran the Nutcracker down. He lowers his head before the rush — step aside, onto dry boards if you can.") },
		{ TEXT("retry"), TEXT("ЕЩЁ РАЗ"), TEXT("ҚАЙТАДАН"), TEXT("TRY AGAIN") },
		{ TEXT("retry_key"), TEXT("R или Enter — сразу на сцену · Esc — к афише"), TEXT("R не Enter — бірден сахнаға · Esc — афишаға"),
			TEXT("R or Enter — straight back on stage · Esc — to the poster") },
		{ TEXT("to_poster"), TEXT("К афише"), TEXT("Афишаға"), TEXT("To the poster") },

		{ TEXT("win_title"), TEXT("ЗАНАВЕС"), TEXT("ШЫМЫЛДЫҚ"), TEXT("CURTAIN") },
		{ TEXT("win_sub"), TEXT("Часы идут. Спектакль доигран."), TEXT("Сағат жүріп тұр. Қойылым аяқталды."), TEXT("The clock runs. The show went on.") },
		{ TEXT("res_time"), TEXT("Время"), TEXT("Уақыт"), TEXT("Time") },
		{ TEXT("res_acc"), TEXT("Меткость"), TEXT("Дәлдік"), TEXT("Accuracy") },
		{ TEXT("res_dmg"), TEXT("Пропущено урона"), TEXT("Алынған зақым"), TEXT("Damage taken") },
		{ TEXT("res_kills"), TEXT("Снеговиков"), TEXT("Аққалалар"), TEXT("Snowmen") },
		{ TEXT("res_score"), TEXT("Очки"), TEXT("Ұпай"), TEXT("Score") },
		{ TEXT("res_best"), TEXT("Рекорд"), TEXT("Рекорд"), TEXT("Best") },
		{ TEXT("again"), TEXT("СЫГРАТЬ ЕЩЁ"), TEXT("ТАҒЫ ОЙНАУ"), TEXT("PLAY AGAIN") },

		{ TEXT("paused"), TEXT("АНТРАКТ"), TEXT("ҮЗІЛІС"), TEXT("INTERMISSION") },
		{ TEXT("resume"), TEXT("ПРОДОЛЖИТЬ"), TEXT("ЖАЛҒАСТЫРУ"), TEXT("RESUME") },
		{ TEXT("restart"), TEXT("Начать заново"), TEXT("Қайта бастау"), TEXT("Restart") },

		{ TEXT("settings"), TEXT("НАСТРОЙКИ"), TEXT("БАПТАУЛАР"), TEXT("SETTINGS") },
		{ TEXT("vol_sound"), TEXT("Звук"), TEXT("Дыбыс"), TEXT("Sound") },
		{ TEXT("vol_music"), TEXT("Музыка"), TEXT("Музыка"), TEXT("Music") },
		{ TEXT("done"), TEXT("ГОТОВО"), TEXT("ДАЙЫН"), TEXT("DONE") },
		{ TEXT("settings_keys"), TEXT("Esc или Enter — закрыть"), TEXT("Esc не Enter — жабу"), TEXT("Esc or Enter — close") },

		{ TEXT("rehearsal"), TEXT("РЕПЕТИЦИЯ"), TEXT("ДАЙЫНДЫҚ"), TEXT("REHEARSAL") },
		{ TEXT("rehearsal_sub"), TEXT("восемь коротких шагов: чему верить и куда стрелять"), TEXT("сегіз қысқа қадам: неге сену, қайда ату керек"),
			TEXT("eight short steps: what to trust and where to shoot") },
		{ TEXT("lesson_step"), TEXT("РЕПЕТИЦИЯ · ШАГ {0} ИЗ {1}"), TEXT("ДАЙЫНДЫҚ · {1} ҚАДАМНЫҢ {0}-ШІСІ"), TEXT("REHEARSAL · STEP {0} OF {1}") },
		{ TEXT("lesson1_title"), TEXT("Иди к меловому кресту"), TEXT("Бормен салынған айқышқа бар"), TEXT("Walk to the chalk cross") },
		{ TEXT("lesson1_text"), TEXT("W A S D — ходьба, мышь — взгляд, пробел — прыжок"), TEXT("W A S D — жүру, тінтуір — қарау, бос орын — секіру"),
			TEXT("W A S D to walk, mouse to look, space to jump") },
		{ TEXT("lesson2_title"), TEXT("Разбей манекен"), TEXT("Манекенді қират"), TEXT("Break the dummy") },
		{ TEXT("lesson2_text"), TEXT("Левая кнопка мыши — выстрел. Этому снеговику нужно два попадания"),
			TEXT("Тінтуірдің сол жақ батырмасы — ату. Бұл аққалаға екі оқ керек"), TEXT("Left mouse button fires. This snowman takes two hits") },
		{ TEXT("lesson3_title"), TEXT("Выстрели в красную защёлку"), TEXT("Қызыл ысырмаға ат"), TEXT("Shoot the red latch") },
		{ TEXT("lesson3_text"), TEXT("Красная защёлка всегда значит «стреляй сюда». Эта опускает мостик"),
			TEXT("Қызыл ысырма әрқашан «осында ат» дегенді білдіреді. Мынау көпірді түсіреді"),
			TEXT("A red latch always means \"shoot here\". This one drops the bridge") },
		{ TEXT("lesson4_title"), TEXT("Перейди мостик и прокатись по сугробу"), TEXT("Көпірден өтіп, күртікпен сырғана"), TEXT("Cross the bridge and slide over the drift") },
		{ TEXT("lesson4_text"), TEXT("По снегу скользишь быстрее, но плохо тормозишь и поворачиваешь"),
			TEXT("Қар үстінде жылдамырақ сырғисың, бірақ тоқтау мен бұрылу қиын"), TEXT("On snow you slide faster, but braking and turning get sloppy") },
		{ TEXT("lesson5_title"), TEXT("Сбей барабанщика"), TEXT("Дабылшыны құлат"), TEXT("Take down the drummer") },
		{ TEXT("lesson5_text"), TEXT("Перед броском он поднимает палочки. Попадёшь в этот момент — бросок сорвётся"),
			TEXT("Лақтырар алдында ол таяқшаларын көтереді. Сол сәтте тигізсең — лақтыра алмайды"),
			TEXT("He raises his sticks before a throw. Hit him right then and the throw is spoiled") },
		{ TEXT("lesson6_title"), TEXT("Увернись от капельдинера"), TEXT("Капельдинерден жалтар"), TEXT("Dodge the usher") },
		{ TEXT("lesson6_text"), TEXT("Перед рывком он опускает голову. Шагни в сторону: врезавшись в декорацию, он оглушён — добивай"),
			TEXT("Ұмтылар алдында ол басын иеді. Шетке аттап кет: декорацияға соғылса, есеңгіреп қалады — сонда ат"),
			TEXT("He lowers his head before a rush. Step aside: once he hits the scenery he is stunned — finish him") },
		{ TEXT("lesson7_title"), TEXT("Растопи сугробы рампой"), TEXT("Күртіктерді рампамен еріт"), TEXT("Melt the drifts with the footlights") },
		{ TEXT("lesson7_text"), TEXT("Из вздувшегося сугроба встаёт снеговик. Защёлка рампы растапливает снег на сцене"),
			TEXT("Ісінген күртіктен аққала тұрады. Рампа ысырмасы сахнадағы қарды ерітеді"),
			TEXT("A swollen drift grows a snowman. The footlights latch melts the snow on stage") },
		{ TEXT("lesson8_title"), TEXT("Заведи часы"), TEXT("Сағатты бұра"), TEXT("Wind the clock") },
		{ TEXT("lesson8_text"), TEXT("Три выстрела в защёлку под циферблатом. После каждого завода она взводится снова"),
			TEXT("Циферблат астындағы ысырмаға үш оқ. Әр бұраудан кейін ол қайта оқталады"),
			TEXT("Three shots at the latch under the dial. It re-arms after every wind") },
		{ TEXT("reh_done"), TEXT("РЕПЕТИЦИЯ ОКОНЧЕНА"), TEXT("ДАЙЫНДЫҚ АЯҚТАЛДЫ"), TEXT("REHEARSAL IS OVER") },
		{ TEXT("reh_sub"), TEXT("На сцене всё то же самое, только под огнём."), TEXT("Сахнада бәрі дәл солай, тек оқ астында."),
			TEXT("On stage it is all the same, only under fire.") },
		{ TEXT("to_stage"), TEXT("НА СЦЕНУ"), TEXT("САХНАҒА"), TEXT("ON STAGE") },
		{ TEXT("reh_repeat"), TEXT("Повторить"), TEXT("Қайталау"), TEXT("Repeat") },
		{ TEXT("reh_keys"), TEXT("Enter — на сцену · R — повторить · Esc — к афише"), TEXT("Enter — сахнаға · R — қайталау · Esc — афишаға"),
			TEXT("Enter — on stage · R — repeat · Esc — to the poster") },
	};
}

void LWLoc::SetLang(int32 Lang)
{
	GLang = FMath::Clamp(Lang, 0, 2);
}

int32 LWLoc::GetLang()
{
	return GLang;
}

FString LWLoc::Str(const TCHAR* Key)
{
	for (const FLWRow& Row : GRows)
	{
		if (FCString::Stricmp(Row.Key, Key) == 0)
		{
			return GLang == 1 ? Row.Kk : (GLang == 2 ? Row.En : Row.Ru);
		}
	}
	return Key;
}
