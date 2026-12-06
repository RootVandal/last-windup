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
		{ TEXT("title1"), TEXT("ЩЕЛКУНЧИК"), TEXT("ЩЕЛКУНЧИК"), TEXT("THE NUTCRACKER") },
		{ TEXT("title2"), TEXT("ПОСЛЕДНИЙ ЗАВОД"), TEXT("СОҢҒЫ БҰРАУ"), TEXT("LAST WIND-UP") },
		{ TEXT("play"), TEXT("ИГРАТЬ"), TEXT("ОЙНАУ"), TEXT("PLAY") },
		{ TEXT("quit"), TEXT("Выход"), TEXT("Шығу"), TEXT("Quit") },
		{ TEXT("controls"), TEXT("WASD: ходьба    Мышь: прицел    ЛКМ: выстрел    Пробел: прыжок    Esc: пауза"), TEXT("WASD: жүру    Тінтуір: көздеу    Сол батырма: ату    Бос орын: секіру    Esc: үзіліс"), TEXT("WASD: move    Mouse: aim    LMB: fire    Space: jump    Esc: pause") },

		{ TEXT("obj_clock"), TEXT("Заведи сценические часы"), TEXT("Сахна сағатын бұра"), TEXT("Wind the stage clock") },
		{ TEXT("obj_stage"), TEXT("Сцену заняли снеговики. Расчисти её"), TEXT("Сахнаны аққалалар басып алды. Тазарт"), TEXT("Snowmen hold the stage. Clear it") },
		{ TEXT("obj_bridge"), TEXT("Проход открыт. Поднимись по мостику к часам"), TEXT("Жол ашылды. Көпірмен сағатқа көтеріл"), TEXT("The way is open. Take the bridge up to the clock") },
		{ TEXT("obj_wind"), TEXT("Заводи часы: три выстрела в защёлку механизма"), TEXT("Сағатты бұра: механизм ысырмасына үш оқ"),
			TEXT("Wind the clock: three shots at the latch on the works") },
		{ TEXT("hint_latch"), TEXT("Стреляй в красную защёлку"), TEXT("Қызыл ысырмаға ат"), TEXT("Shoot the red latch") },

		{ TEXT("lose_title"), TEXT("ТЫ ПРОИГРАЛ"), TEXT("СЕН ЖЕҢІЛДІҢ"), TEXT("YOU LOST") },
		{ TEXT("cause_drummer"), TEXT("Тебя сбил снежок. Стреляй в барабанщика, когда он поднимает палочки."), TEXT("Сені қар кесегі құлатты. Дабылшы таяқшаларын көтергенде оны ат."), TEXT("A snowball got you. Shoot the drummer when he raises his sticks.") },
		{ TEXT("cause_usher"), TEXT("Тебя сбил капельдинер. Перед рывком он опускает голову: отходи в сторону."), TEXT("Сені капельдинер қағып кетті. Ол ұмтылар алдында басын иеді: шетке кет."), TEXT("The usher ran you over. He lowers his head before charging: step aside.") },
		{ TEXT("retry"), TEXT("ЗАНОВО"), TEXT("ҚАЙТАДАН"), TEXT("RETRY") },
		{ TEXT("retry_key"), TEXT("R или Enter: заново    Esc: в меню"), TEXT("R не Enter: қайтадан    Esc: мәзірге"), TEXT("R or Enter: retry    Esc: menu") },
		{ TEXT("to_poster"), TEXT("В меню"), TEXT("Мәзірге"), TEXT("Menu") },

		{ TEXT("win_title"), TEXT("ПОБЕДА"), TEXT("ЖЕҢІС"), TEXT("VICTORY") },
		{ TEXT("win_sub"), TEXT("Часы снова идут!"), TEXT("Сағат қайта жүріп тұр!"), TEXT("The clock is running again!") },
		{ TEXT("res_time"), TEXT("Время"), TEXT("Уақыт"), TEXT("Time") },
		{ TEXT("res_acc"), TEXT("Меткость"), TEXT("Дәлдік"), TEXT("Accuracy") },
		{ TEXT("res_dmg"), TEXT("Пропущено урона"), TEXT("Алынған зақым"), TEXT("Damage taken") },
		{ TEXT("res_kills"), TEXT("Снеговиков"), TEXT("Аққалалар"), TEXT("Snowmen") },
		{ TEXT("res_score"), TEXT("Очки"), TEXT("Ұпай"), TEXT("Score") },
		{ TEXT("res_best"), TEXT("Рекорд"), TEXT("Рекорд"), TEXT("Best") },
		{ TEXT("again"), TEXT("ИГРАТЬ ЕЩЁ"), TEXT("ТАҒЫ ОЙНАУ"), TEXT("PLAY AGAIN") },

		{ TEXT("paused"), TEXT("ПАУЗА"), TEXT("ҮЗІЛІС"), TEXT("PAUSED") },
		{ TEXT("resume"), TEXT("ПРОДОЛЖИТЬ"), TEXT("ЖАЛҒАСТЫРУ"), TEXT("RESUME") },
		{ TEXT("restart"), TEXT("Начать заново"), TEXT("Қайта бастау"), TEXT("Restart") },

		{ TEXT("settings"), TEXT("НАСТРОЙКИ"), TEXT("БАПТАУЛАР"), TEXT("SETTINGS") },
		{ TEXT("vol_sound"), TEXT("Звук"), TEXT("Дыбыс"), TEXT("Sound") },
		{ TEXT("vol_music"), TEXT("Музыка"), TEXT("Музыка"), TEXT("Music") },
		{ TEXT("done"), TEXT("ГОТОВО"), TEXT("ДАЙЫН"), TEXT("DONE") },
		{ TEXT("settings_keys"), TEXT("Esc или Enter: закрыть"), TEXT("Esc не Enter: жабу"), TEXT("Esc or Enter: close") },

		{ TEXT("rehearsal"), TEXT("ОБУЧЕНИЕ"), TEXT("ОҚЫТУ"), TEXT("TUTORIAL") },
		{ TEXT("lesson_step"), TEXT("Обучение: шаг {0} из {1}"), TEXT("Оқыту: {1} қадамның {0}-шісі"), TEXT("Tutorial: step {0} of {1}") },
		{ TEXT("lesson1_title"), TEXT("Иди к меловому кресту"), TEXT("Бормен салынған айқышқа бар"), TEXT("Walk to the chalk cross") },
		{ TEXT("lesson1_text"), TEXT("WASD: ходьба, мышь: обзор, пробел: прыжок"), TEXT("WASD: жүру, тінтуір: қарау, бос орын: секіру"), TEXT("WASD to walk, mouse to look, space to jump") },
		{ TEXT("lesson2_title"), TEXT("Разбей манекен"), TEXT("Манекенді қират"), TEXT("Break the dummy") },
		{ TEXT("lesson2_text"), TEXT("Стреляй левой кнопкой мыши. Этому снеговику нужно два попадания"), TEXT("Тінтуірдің сол батырмасымен ат. Бұл аққалаға екі оқ керек"), TEXT("Fire with the left mouse button. This snowman takes two hits") },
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
		{ TEXT("lesson6_text"), TEXT("Перед рывком он опускает голову. Отойди в сторону: он врежется в стену и на пару секунд замрёт"), TEXT("Ұмтылар алдында ол басын иеді. Шетке кет: ол қабырғаға соғылып, бірнеше секунд қатып қалады"), TEXT("He lowers his head before charging. Step aside: he hits the wall and freezes for a couple of seconds") },
		{ TEXT("lesson7_title"), TEXT("Растопи сугробы рампой"), TEXT("Күртіктерді рампамен еріт"), TEXT("Melt the drifts with the footlights") },
		{ TEXT("lesson7_text"), TEXT("Из большого сугроба появляется снеговик. Защёлка рампы растапливает снег"), TEXT("Үлкен күртіктен аққала шығады. Рампа ысырмасы қарды ерітеді"), TEXT("A big drift spawns a snowman. The footlights latch melts the snow") },
		{ TEXT("lesson8_title"), TEXT("Заведи часы"), TEXT("Сағатты бұра"), TEXT("Wind the clock") },
		{ TEXT("lesson8_text"), TEXT("Попади три раза в защёлку под циферблатом"), TEXT("Циферблат астындағы ысырмаға үш рет тигіз"), TEXT("Hit the latch under the dial three times") },
		{ TEXT("reh_done"), TEXT("ОБУЧЕНИЕ ПРОЙДЕНО"), TEXT("ОҚЫТУ АЯҚТАЛДЫ"), TEXT("TUTORIAL COMPLETE") },
		{ TEXT("reh_sub"), TEXT("Теперь то же самое, но в бою."), TEXT("Енді дәл солай, бірақ шайқаста."), TEXT("Now the same thing, but in a fight.") },
		{ TEXT("to_stage"), TEXT("ИГРАТЬ"), TEXT("ОЙНАУ"), TEXT("PLAY") },
		{ TEXT("reh_repeat"), TEXT("Повторить"), TEXT("Қайталау"), TEXT("Repeat") },
		{ TEXT("reh_keys"), TEXT("Enter: играть    R: повторить    Esc: в меню"), TEXT("Enter: ойнау    R: қайталау    Esc: мәзірге"), TEXT("Enter: play    R: repeat    Esc: menu") },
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
