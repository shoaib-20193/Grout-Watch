PRAGMA foreign_keys = ON;

-- Genres (14)
INSERT INTO genres (id, name) VALUES
(1, 'Drama'),
(2, 'Sci-Fi'),
(3, 'Thriller'),
(4, 'Comedy'),
(5, 'Action'),
(6, 'Mystery'),
(7, 'Crime'),
(8, 'Animation'),
(9, 'Romance'),
(10, 'Adventure'),
(11, 'Fantasy'),
(12, 'Documentary'),
(13, 'Horror'),
(14, 'Family');

-- Moods (8)
INSERT INTO moods (id, name) VALUES
(1, 'Cerebral'),
(2, 'Heartwarming'),
(3, 'Suspenseful'),
(4, 'Cozy'),
(5, 'Gritty'),
(6, 'Whimsical'),
(7, 'Melancholic'),
(8, 'Exhilarating');

-- Directors (16)
INSERT INTO directors (id, name, birth_year, country, bio) VALUES
(1, 'Christopher Nolan', 1970, 'UK', 'Known for nonlinear storytelling and grand practical sci-fi epics.'),
(2, 'Denis Villeneuve', 1967, 'Canada', 'Atmospheric visual stylist crafting meditative sci-fi and tense thrillers.'),
(3, 'Greta Gerwig', 1983, 'USA', 'Sharp character-driven comedies and intimate coming-of-age dramas.'),
(4, 'Bong Joon-ho', 1969, 'South Korea', 'Genre-bending social satires mixing dark humor and razor-sharp suspense.'),
(5, 'Hayao Miyazaki', 1941, 'Japan', 'Hand-drawn animation master of wonder, flight, and ecological fable.'),
(6, 'Makoto Shinkai', 1973, 'Japan', 'Lush animated romances exploring distance, time, and memory.'),
(7, 'David Fincher', 1962, 'USA', 'Meticulous director of obsessive procedural mysteries and dark thrillers.'),
(8, 'Wes Anderson', 1969, 'USA', 'Symmetrical storybook worlds filled with deadpan wit and eccentric ensembles.'),
(9, 'Celine Sciamma', 1978, 'France', 'Intimate French cinema focused on memory, gaze, and quiet emotion.'),
(10, 'Guillermo del Toro', 1964, 'Mexico', 'Gothic fairy tales uniting creature craft with deeply human empathy.'),
(11, 'Rian Johnson', 1973, 'USA', 'Playful mystery architect reviving classic whodunits with modern twists.'),
(12, 'Park Chan-wook', 1963, 'South Korea', 'Visually opulent psychological thrillers of obsession and fate.'),
(13, 'Satoshi Kon', 1963, 'Japan', 'Boundary-blurring animated thrillers exploring dreams and identity.'),
(14, 'Alfonso Cuaron', 1961, 'Mexico', 'Immersive long-take dramas spanning intimate memory and orbital survival.'),
(15, 'Damien Chazelle', 1985, 'USA', 'Kinetic musical and character studies driven by rhythm and ambition.'),
(16, 'Nadia Hashmi', 1982, 'Pakistan', 'Independent South Asian filmmaker exploring urban memory and quiet realism.');

-- Actors (60) - includes two distinct "Chris Evans" (ID 12 and ID 57) and disconnected pair (59, 60)
INSERT INTO actors (id, name, birth_year, country, bio) VALUES
(1, 'Leonardo DiCaprio', 1974, 'USA', 'Acclaimed dramatic lead across historical epics and cerebral thrillers.'),
(2, 'Cillian Murphy', 1976, 'Ireland', 'Intense character actor equally at home in quiet indies and blockbusters.'),
(3, 'Marion Cotillard', 1975, 'France', 'Versatile French performer across intimate dramas and global thrillers.'),
(4, 'Tom Hardy', 1977, 'UK', 'Transformative actor known for physically charged and enigmatic roles.'),
(5, 'Joseph Gordon-Levitt', 1981, 'USA', 'Sharp ensemble performer bridging indie comedy and heist thrillers.'),
(6, 'Matthew McConaughey', 1969, 'USA', 'Charismatic lead known for soulful Southern dramas and cosmic voyages.'),
(7, 'Anne Hathaway', 1982, 'USA', 'Dynamic actor spanning heartfelt musicals, comedy, and sci-fi.'),
(8, 'Jessica Chastain', 1977, 'USA', 'Commanding dramatic presence in character studies and espionage.'),
(9, 'Emily Blunt', 1983, 'UK', 'Agile performer across sharp thrillers, sci-fi, and period comedy.'),
(10, 'Rebecca Ferguson', 1983, 'Sweden', 'Poised dramatic and action star anchored in sci-fi epics.'),
(11, 'Timothee Chalamet', 1995, 'USA', 'Nuanced young lead across coming-of-age drama and grand fantasy.'),
(12, 'Chris Evans', 1981, 'USA', 'American ensemble and action star appearing in mysteries and sci-fi.'),
(13, 'Florence Pugh', 1996, 'UK', 'Fierce expressive performer in period drama and psychological cinema.'),
(14, 'Saoirse Ronan', 1994, 'Ireland', 'Four-time Oscar-nominated lead of luminous coming-of-age stories.'),
(15, 'Emma Stone', 1988, 'USA', 'Witty dramatic and musical lead with sharp comedic timing.'),
(16, 'Ryan Gosling', 1980, 'Canada', 'Deadpan romantic and neo-noir lead balancing intensity with humor.'),
(17, 'Amy Adams', 1974, 'USA', 'Deeply empathetic performer across linguistics sci-fi and drama.'),
(18, 'Jeremy Renner', 1971, 'USA', 'Grounded dramatic and thriller specialist.'),
(19, 'Jake Gyllenhaal', 1970, 'USA', 'Chameleonic actor drawn to obsessive mysteries and noir thrillers.'),
(20, 'Hugh Jackman', 1968, 'Australia', 'Theatrical powerhouse spanning stage musicals, prestige mysteries, and action.'),
(21, 'Christian Bale', 1974, 'UK', 'Intensely committed dramatic lead across crime, magic, and action.'),
(22, 'Scarlett Johansson', 1984, 'USA', 'Subtle and magnetic presence in indie romance and sci-fi.'),
(23, 'Mark Ruffalo', 1967, 'USA', 'Warm, grounded ensemble anchor in investigative and family dramas.'),
(24, 'Song Kang-ho', 1967, 'South Korea', 'Iconic Korean actor blending everyday vulnerability with dark satire.'),
(25, 'Choi Woo-shik', 1990, 'South Korea', 'Nimble dramatic actor in contemporary Korean thrillers and romance.'),
(26, 'Park So-dam', 1991, 'South Korea', 'Precise, charismatic star of genre-blending Korean cinema.'),
(27, 'Tilda Swinton', 1960, 'UK', 'Otherworldly performer in eccentric ensembles and arthouse cinema.'),
(28, 'Ralph Fiennes', 1962, 'UK', 'Exactingly witty lead across literary comedy and historical drama.'),
(29, 'Tony Revolori', 1996, 'USA', 'Dryly comedic ensemble actor known for deadpan timing.'),
(30, 'Willem Dafoe', 1955, 'USA', 'Expressive veteran actor spanning gothic horror, comedy, and animation.'),
(31, 'Daniel Craig', 1968, 'UK', 'Wry detective and action lead with razor-sharp screen command.'),
(32, 'Ana de Armas', 1988, 'Cuba', 'Warm and steely performer in neo-noir and whodunit mysteries.'),
(33, 'Rumi Hiiragi', 1987, 'Japan', 'Beloved voice actress known for classic animated coming-of-age tales.'),
(34, 'Miyu Irino', 1988, 'Japan', 'Expressive Japanese voice performer across fantasy and drama.'),
(35, 'Mari Natsuki', 1952, 'Japan', 'Veteran Japanese stage and voice performer with commanding presence.'),
(36, 'Ryunosuke Kamiki', 1993, 'Japan', 'Acclaimed voice and live-action lead of modern Japanese animation.'),
(37, 'Mone Kamishiraishi', 1998, 'Japan', 'Warm Japanese actress and singer famed for heartfelt animated leads.'),
(38, 'Chieko Baisho', 1941, 'Japan', 'Classic Japanese screen and voice icon of gentle resilience.'),
(39, 'Takuya Kimura', 1972, 'Japan', 'Charismatic Japanese star of romantic drama and animated fantasy.'),
(40, 'Junko Iwao', 1970, 'Japan', 'Distinctive voice actress known for psychological animated thrillers.'),
(41, 'Megumi Hayashibara', 1967, 'Japan', 'Legendary voice talent bridging surreal sci-fi and classic anime.'),
(42, 'Adele Haenel', 1989, 'France', 'Fierce French dramatic lead defined by quiet emotional precision.'),
(43, 'Noemie Merlant', 1988, 'France', 'Luminous French actress in historical drama and ensemble comedy.'),
(44, 'Ivana Baquero', 1994, 'Spain', 'Spanish actress best known for dark historical fantasy.'),
(45, 'Sergi Lopez', 1965, 'Spain', 'Formidable Spanish character actor in drama and gothic fable.'),
(46, 'Maribel Verdu', 1970, 'Spain', 'Acclaimed Spanish dramatic lead across European and Latin cinema.'),
(47, 'Gael Garcia Bernal', 1978, 'Mexico', 'Vibrant international actor in road dramas, fantasy, and comedy.'),
(48, 'Diego Luna', 1979, 'Mexico', 'Charismatic Mexican actor in coming-of-age stories and sci-fi.'),
(49, 'Sandra Bullock', 1964, 'USA', 'Enduring screen lead spanning survival sci-fi and romantic comedy.'),
(50, 'George Clooney', 1961, 'USA', 'Classic ensemble charm across heist comedy, drama, and space survival.'),
(51, 'Miles Teller', 1987, 'USA', 'Driven young actor in intense musical and aviation dramas.'),
(52, 'J.K. Simmons', 1955, 'USA', 'Unforgettable character powerhouse across drama, comedy, and animation.'),
(53, 'Choi Min-sik', 1962, 'South Korea', 'Titan of Korean cinema known for fiercely visceral thrillers.'),
(54, 'Kang Hye-jung', 2002, 'South Korea', 'Nuanced Korean dramatic performer in psychological cinema.'),
(55, 'Kim Tae-ri', 1990, 'South Korea', 'Magnetic Korean lead in period mysteries and sci-fi ensembles.'),
(56, 'Ha Jung-woo', 1978, 'South Korea', 'Versatile Korean star of procedural crime and period thrillers.'),
(57, 'Chris Evans', 1966, 'UK', 'British theatre and indie film actor specializing in quiet coastal dramas.'),
(58, 'Dev Patel', 1990, 'UK', 'Soulful international lead across adventure, fable, and drama.'),
(59, 'Tariq Mahmood', 1975, 'Pakistan', 'Lahore-based theatre and independent film actor.'),
(60, 'Zara Qureshi', 1988, 'Pakistan', 'Independent South Asian actress known for naturalistic urban dramas.');

-- Movies (48)
INSERT INTO movies (id, title, release_year, runtime_minutes, catalog_rating, language, synopsis, poster_color) VALUES
(1, 'Inception', 2010, 148, 8.8, 'English', 'A skilled thief who steals secrets from within dreams is offered a chance at redemption by planting an idea instead.', '#1b3b6f'),
(2, 'Interstellar', 2014, 169, 8.7, 'English', 'Explorers travel through a wormhole near Saturn to find a habitable home for a fading Earth.', '#0f2027'),
(3, 'The Prestige', 2006, 130, 8.5, 'English', 'Two rival stage magicians in Victorian London spiral into obsession as each tries to outwit the other.', '#2c1e38'),
(4, 'Dunkirk', 2017, 106, 7.8, 'English', 'Allied soldiers trapped on the beaches of Dunkirk fight for survival across land, sea, and sky.', '#36454f'),
(5, 'Oppenheimer', 2023, 180, 8.4, 'English', 'The story of theoretical physicist J. Robert Oppenheimer and the creation of the atomic bomb.', '#7c2d12'),
(6, 'Arrival', 2016, 116, 7.9, 'English', 'A linguist works to decipher the language of mysterious spacecraft before global tensions erupt.', '#2e4053'),
(7, 'Prisoners', 2013, 153, 8.1, 'English', 'When two young girls vanish in a quiet town, a desperate father takes matters into his own hands.', '#2d3436'),
(8, 'Dune', 2021, 155, 8.0, 'English', 'A young noble heir must navigate deadly politics on a desert planet that holds the galaxy''s most vital resource.', '#9a6b32'),
(9, 'Blade Runner 2049', 2017, 164, 8.0, 'English', 'A young blade runner uncovers a long-buried secret that leads him on a search for a missing predecessor.', '#b45309'),
(10, 'Sicario', 2015, 121, 7.6, 'English', 'An idealistic FBI agent is enlisted by a secretive task force on an escalating border mission.', '#4a3b2c'),
(11, 'Little Women', 2019, 135, 7.8, 'English', 'Four sisters come of age in post-Civil War Massachusetts as they balance ambition, love, and family.', '#7f4f24'),
(12, 'Lady Bird', 2017, 94, 7.4, 'English', 'A fiercely independent Sacramento teenager navigates senior year, friendship, and a turbulent bond with her mother.', '#9d174d'),
(13, 'Frances Ha', 2012, 86, 7.4, 'English', 'An aspiring New York dancer bounces between apartments and dreams while clinging to her closest friendship.', '#374151'),
(14, 'Parasite', 2019, 132, 8.5, 'Korean', 'A struggling family schemes their way into the household of a wealthy clan, sparking unforeseen chaos.', '#1e3a2f'),
(15, 'Memories of Murder', 2003, 131, 8.1, 'Korean', 'Two provincial detectives clash over methods while investigating a series of chilling crimes in rural Korea.', '#3f4238'),
(16, 'Snowpiercer', 2013, 126, 7.1, 'English', 'Survivors of a frozen Earth live aboard a perpetually moving train divided strictly by class.', '#1e293b'),
(17, 'Okja', 2017, 120, 7.3, 'Korean', 'A young girl risks everything to rescue her gentle giant companion from a ruthless food conglomerate.', '#166534'),
(18, 'Spirited Away', 2001, 125, 8.6, 'Japanese', 'A ten-year-old girl wanders into a realm of spirits and must work to free her transformed parents.', '#881337'),
(19, 'Howl''s Moving Castle', 2004, 119, 8.2, 'Japanese', 'Cursed with old age by a jealous witch, a young hatter seeks refuge in a wizard''s walking castle.', '#1e40af'),
(20, 'Princess Mononoke', 1997, 134, 8.3, 'Japanese', 'Caught between forest gods and an iron-making town, a cursed prince searches for balance and healing.', '#14532d'),
(21, 'Your Name', 2016, 106, 8.4, 'Japanese', 'Two teenagers living worlds apart mysteriously begin swapping bodies, forging an unforgettable bond.', '#1d4ed8'),
(22, 'Weathering with You', 2019, 112, 7.5, 'Japanese', 'A runaway boy in rain-drenched Tokyo meets a girl who possesses the miraculous power to clear the sky.', '#0369a1'),
(23, 'Suzume', 2022, 122, 7.6, 'Japanese', 'A teenage girl journeys across Japan closing mystical doors that unleash disasters.', '#0e7490'),
(24, 'Zodiac', 2007, 157, 7.7, 'English', 'Reporters and detectives become consumed by a decades-long hunt for a taunting cipher-writing killer.', '#422006'),
(25, 'Gone Girl', 2014, 149, 8.1, 'English', 'When his wife suddenly vanishes, a husband finds media scrutiny and dark secrets closing in on him.', '#1f2937'),
(26, 'Se7en', 1995, 127, 8.6, 'English', 'Two mismatched detectives hunt a methodical killer staging crimes around the seven deadly sins.', '#27272a'),
(27, 'The Grand Budapest Hotel', 2014, 99, 8.1, 'English', 'A legendary hotel concierge and his trusted lobby boy become embroiled in the theft of a priceless painting.', '#9d4edd'),
(28, 'Fantastic Mr. Fox', 2009, 87, 7.9, 'English', 'A suave fox risks his family''s safety to pull off one final raid against three mean local farmers.', '#b45309'),
(29, 'Moonrise Kingdom', 2012, 94, 7.8, 'English', 'Two twelve-year-old sweethearts flee their New England island town, prompting a frantic island-wide search.', '#a16207'),
(30, 'Portrait of a Lady on Fire', 2019, 122, 8.1, 'French', 'On an isolated island in 18th-century France, a painter is hired to paint a portrait of a reluctant bride.', '#7f1d1d'),
(31, 'Petite Maman', 2021, 72, 7.5, 'French', 'While helping clear her late grandmother''s home, an eight-year-old girl befriends a mysterious girl her own age.', '#4d7c0f'),
(32, 'Pan''s Labyrinth', 2006, 118, 8.2, 'Spanish', 'In 1944 Spain, a bookish girl discovers an ancient labyrinth guarded by a faun offering three mythic trials.', '#134e4a'),
(33, 'The Shape of Water', 2017, 123, 7.3, 'English', 'A lonely custodian at a Cold War laboratory forms a tender bond with an amphibious creature held captive.', '#0f766e'),
(34, 'Guillermo del Toro''s Pinocchio', 2022, 117, 7.6, 'English', 'A wooden puppet brought miraculously to life learns empathy and courage in interwar Italy.', '#78350f'),
(35, 'Knives Out', 2019, 130, 7.9, 'English', 'A sharp-minded detective investigates the sudden death of an eccentric crime novelist at his family estate.', '#991b1b'),
(36, 'Glass Onion', 2022, 139, 7.1, 'English', 'Detective Benoit Blanc travels to a private Greek island where a billionaire''s murder mystery turns deadly.', '#0284c7'),
(37, 'Looper', 2012, 119, 7.4, 'English', 'A hitman who eliminates targets sent back from the future is confronted with his own older self.', '#334155'),
(38, 'Brick', 2005, 110, 7.2, 'English', 'A sharp-tongued teenager infiltrates his California high school''s shadowy underworld to solve a disappearance.', '#451a03'),
(39, 'Oldboy', 2003, 120, 8.3, 'Korean', 'After fifteen years of unexplained captivity, a man is suddenly released with five days to uncover why.', '#4c0519'),
(40, 'The Handmaiden', 2016, 145, 8.1, 'Korean', 'A con artist hires a pickpocket as a handmaiden to swindle a Japanese heiress, only for loyalties to twist.', '#3b0764'),
(41, 'Decision to Leave', 2022, 139, 7.3, 'Korean', 'An insomniac detective falls under the spell of the enigmatic widow at the center of a mountain death.', '#1e3a5f'),
(42, 'Perfect Blue', 1997, 82, 8.0, 'Japanese', 'A pop idol transitions into acting while an obsessive stalker blurs the boundary between stage and reality.', '#312e81'),
(43, 'Paprika', 2006, 90, 7.7, 'Japanese', 'When an experimental dream-sharing device is stolen, a therapist enters patients'' dreams to stop chaos.', '#be123c'),
(44, 'Gravity', 2013, 91, 7.7, 'English', 'Stranded in orbit after debris destroys their shuttle, an astronaut fights to return safely to Earth.', '#090d16'),
(45, 'Children of Men', 2006, 109, 7.9, 'English', 'In a bleak near-future without new births, a disillusioned bureaucrat must escort a pregnant refugee to safety.', '#475569'),
(46, 'Whiplash', 2014, 106, 8.5, 'English', 'An ambitious jazz drummer pushes himself to the brink under an uncompromising conservatory instructor.', '#713f12'),
(47, 'La La Land', 2016, 128, 8.0, 'English', 'An aspiring actress and a jazz pianist pursue their artistic dreams in sun-soaked Los Angeles.', '#4c1d95'),
(48, 'Lahore Rain', 2023, 98, 7.8, 'Urdu', 'During monsoon season in old Lahore, a bookbinder and a radio archivist reconnect over a box of lost tapes.', '#065f46');

-- Movie Directors
INSERT INTO movie_directors (movie_id, director_id) VALUES
(1, 1), (2, 1), (3, 1), (4, 1), (5, 1),
(6, 2), (7, 2), (8, 2), (9, 2), (10, 2),
(11, 3), (12, 3), (13, 3),
(14, 4), (15, 4), (16, 4), (17, 4),
(18, 5), (19, 5), (20, 5),
(21, 6), (22, 6), (23, 6),
(24, 7), (25, 7), (26, 7),
(27, 8), (28, 8), (29, 8),
(30, 9), (31, 9),
(32, 10), (33, 10), (34, 10),
(35, 11), (36, 11), (37, 11), (38, 11),
(39, 12), (40, 12), (41, 12),
(42, 13), (43, 13),
(44, 14), (45, 14),
(46, 15), (47, 15),
(48, 16);

-- Movie Genres
INSERT INTO movie_genres (movie_id, genre_id) VALUES
(1, 2), (1, 5), (1, 3),
(2, 2), (2, 1), (2, 10),
(3, 1), (3, 6), (3, 3),
(4, 1), (4, 5), (4, 3),
(5, 1), (5, 12),
(6, 2), (6, 1), (6, 6),
(7, 7), (7, 1), (7, 6),
(8, 2), (8, 10), (8, 1),
(9, 2), (9, 6), (9, 3),
(10, 7), (10, 3), (10, 5),
(11, 1), (11, 9),
(12, 1), (12, 4),
(13, 4), (13, 1),
(14, 3), (14, 1), (14, 4),
(15, 7), (15, 6), (15, 1),
(16, 2), (16, 5), (16, 3),
(17, 10), (17, 1), (17, 2),
(18, 8), (18, 11), (18, 14),
(19, 8), (19, 11), (19, 9),
(20, 8), (20, 10), (20, 11),
(21, 8), (21, 9), (21, 11),
(22, 8), (22, 9), (22, 11),
(23, 8), (23, 10), (23, 11),
(24, 7), (24, 6), (24, 3),
(25, 3), (25, 6), (25, 1),
(26, 7), (26, 6), (26, 3),
(27, 4), (27, 10), (27, 1),
(28, 8), (28, 4), (28, 14),
(29, 4), (29, 9), (29, 1),
(30, 1), (30, 9),
(31, 1), (31, 11),
(32, 11), (32, 1), (32, 3),
(33, 11), (33, 9), (33, 1),
(34, 8), (34, 11), (34, 14),
(35, 6), (35, 4), (35, 7),
(36, 6), (36, 4),
(37, 2), (37, 5), (37, 3),
(38, 6), (38, 7), (38, 1),
(39, 3), (39, 6), (39, 5),
(40, 3), (40, 1), (40, 9),
(41, 6), (41, 9), (41, 3),
(42, 8), (42, 3), (42, 13),
(43, 8), (43, 2), (43, 6),
(44, 2), (44, 3), (44, 1),
(45, 2), (45, 1), (45, 3),
(46, 1), (46, 3),
(47, 9), (47, 1), (47, 4),
(48, 1), (48, 9);

-- Movie Moods
INSERT INTO movie_moods (movie_id, mood_id) VALUES
(1, 1), (1, 8),
(2, 1), (2, 7),
(3, 1), (3, 3),
(4, 3), (4, 8),
(5, 1), (5, 3),
(6, 1), (6, 7),
(7, 5), (7, 3),
(8, 8), (8, 1),
(9, 7), (9, 1),
(10, 5), (10, 3),
(11, 2), (11, 4),
(12, 2), (12, 6),
(13, 6), (13, 4),
(14, 3), (14, 5),
(15, 5), (15, 3),
(16, 5), (16, 8),
(17, 2), (17, 6),
(18, 6), (18, 2),
(19, 6), (19, 4),
(20, 8), (20, 1),
(21, 2), (21, 7),
(22, 7), (22, 2),
(23, 8), (23, 2),
(24, 1), (24, 3),
(25, 3), (25, 5),
(26, 5), (26, 3),
(27, 6), (27, 4),
(28, 6), (28, 4),
(29, 6), (29, 2),
(30, 7), (30, 1),
(31, 4), (31, 2),
(32, 5), (32, 7),
(33, 2), (33, 6),
(34, 2), (34, 7),
(35, 6), (35, 3),
(36, 6), (36, 8),
(37, 1), (37, 5),
(38, 1), (38, 5),
(39, 5), (39, 3),
(40, 3), (40, 1),
(41, 7), (41, 3),
(42, 3), (42, 1),
(43, 6), (43, 1),
(44, 3), (44, 8),
(45, 5), (45, 7),
(46, 8), (46, 3),
(47, 2), (47, 7),
(48, 4), (48, 7);

-- Movie Cast (rich connected network across 1..47, plus isolated movie 48 with actors 59 & 60, plus UK Chris Evans 57)
INSERT INTO movie_cast (movie_id, actor_id, character_name, billing_order) VALUES
(1, 1, 'Dom Cobb', 1),
(1, 5, 'Arthur', 2),
(1, 4, 'Eames', 3),
(1, 2, 'Robert Fischer', 4),
(1, 3, 'Mal Cobb', 5),

(2, 6, 'Joseph Cooper', 1),
(2, 7, 'Amelia Brand', 2),
(2, 8, 'Murphy Cooper', 3),
(2, 11, 'Young Tom', 4),

(3, 20, 'Robert Angier', 1),
(3, 21, 'Alfred Borden', 2),
(3, 22, 'Olivia Wenscombe', 3),
(3, 10, 'Julia McCullough (Archivist)', 4),

(4, 4, 'Farrier', 1),
(4, 2, 'Shivering Soldier', 2),
(4, 57, 'Commander Bolton', 3),

(5, 2, 'J. Robert Oppenheimer', 1),
(5, 9, 'Kitty Oppenheimer', 2),
(5, 13, 'Jean Tatlock', 3),

(6, 17, 'Louise Banks', 1),
(6, 18, 'Ian Donnelly', 2),

(7, 20, 'Keller Dover', 1),
(7, 19, 'Detective Loki', 2),

(8, 11, 'Paul Atreides', 1),
(8, 10, 'Lady Jessica', 2),

(9, 16, 'Officer K', 1),
(9, 32, 'Joi', 2),

(10, 9, 'Kate Macer', 1),
(10, 18, 'Task Analyst', 2),

(11, 14, 'Jo March', 1),
(11, 13, 'Amy March', 2),
(11, 11, 'Laurie Laurence', 3),
(11, 15, 'Meg March', 4),

(12, 14, 'Christine Lady Bird McPherson', 1),
(12, 11, 'Kyle Scheible', 2),

(13, 15, 'Sophie', 1),
(13, 17, 'Dance Mentor', 2),

(14, 24, 'Kim Ki-taek', 1),
(14, 25, 'Ki-woo', 2),
(14, 26, 'Ki-jung', 3),

(15, 24, 'Detective Park Doo-man', 1),
(15, 53, 'Archivist Witness', 2),

(16, 12, 'Curtis Everett', 1),
(16, 27, 'Minister Mason', 2),
(16, 24, 'Namgoong Minsu', 3),

(17, 27, 'Lucy Mirando', 1),
(17, 19, 'Johnny Wilcox', 2),
(17, 25, 'Kim', 3),

(18, 33, 'Chihiro Ogino', 1),
(18, 34, 'Haku', 2),
(18, 35, 'Yubaba', 3),

(19, 38, 'Sophie', 1),
(19, 39, 'Howl', 2),
(19, 36, 'Markl', 3),

(20, 34, 'Ashitaka (Archival)', 1),
(20, 35, 'Moro Clan Elder', 2),

(21, 36, 'Taki Tachibana', 1),
(21, 37, 'Mitsuha Miyamizu', 2),

(22, 36, 'Taki Cameo', 1),
(22, 37, 'Mitsuha Cameo', 2),

(23, 36, 'Souta Munakata', 1),
(23, 33, 'Tamaki Guide', 2),

(24, 19, 'Robert Graysmith', 1),
(24, 23, 'Inspector Dave Toschi', 2),

(25, 16, 'Nick Cameo', 1),
(25, 19, 'Investigative Reporter', 2),

(26, 23, 'Detective Sommerset Assistant', 1),
(26, 22, 'Case Archivist', 2),

(27, 28, 'Monsieur Gustave H.', 1),
(27, 29, 'Zero Moustafa', 2),
(27, 27, 'Madame D.', 3),
(27, 14, 'Agatha', 4),
(27, 30, 'J.G. Jopling', 5),

(28, 50, 'Mr. Fox', 1),
(28, 30, 'Rat', 2),
(28, 27, 'Badger Counsel', 3),

(29, 27, 'Social Services', 1),
(29, 29, 'Camp Scout', 2),
(29, 28, 'Narrator', 3),

(30, 42, 'Marianne', 1),
(30, 43, 'Heloise', 2),
(30, 3, 'Countess Guest', 3),

(31, 43, 'Mother', 1),
(31, 42, 'Aunt', 2),

(32, 44, 'Ofelia', 1),
(32, 45, 'Captain Vidal', 2),
(32, 46, 'Mercedes', 3),

(33, 30, 'Giles Advisor', 1),
(33, 45, 'Cold War Liaison', 2),
(33, 17, 'Lab Linguist', 3),

(34, 27, 'Wood Sprite', 1),
(34, 30, 'Sebastian J. Cricket', 2),

(35, 31, 'Benoit Blanc', 1),
(35, 32, 'Marta Cabrera', 2),
(35, 12, 'Ransom Drysdale', 3),

(36, 31, 'Benoit Blanc', 1),
(36, 58, 'Lionel Cameo', 2),
(36, 57, 'British Guest', 3),

(37, 5, 'Young Joe', 1),
(37, 9, 'Sara', 2),

(38, 5, 'Brendan Frye', 1),
(38, 57, 'Vice Principal Trueman', 2),

(39, 53, 'Oh Dae-su', 1),
(39, 54, 'Mi-do', 2),

(40, 55, 'Sook-hee', 1),
(40, 56, 'Count Fujiwara', 2),

(41, 55, 'Song Seo-rae', 1),
(41, 24, 'Veteran Inspector', 2),

(42, 40, 'Mima Kirigoe', 1),
(42, 41, 'Rumi Hidaka', 2),
(42, 35, 'Agency Director', 3),

(43, 41, 'Dr. Atsuko Chiba / Paprika', 1),
(43, 36, 'Lab Assistant', 2),

(44, 49, 'Dr. Ryan Stone', 1),
(44, 50, 'Matt Kowalski', 2),

(45, 46, 'Julian', 1),
(45, 47, 'Faron', 2),
(45, 48, 'Activist Leader', 3),

(46, 51, 'Andrew Neiman', 1),
(46, 52, 'Terence Fletcher', 2),

(47, 16, 'Sebastian Wilder', 1),
(47, 15, 'Mia Dolan', 2),
(47, 52, 'Bill', 3),

(48, 59, 'Imran Siddiqui', 1),
(48, 60, 'Nadia Farooq', 2);

-- Initial Users (2)
INSERT INTO users (id, username, display_name) VALUES
(1, 'alex', 'Alex Mercer'),
(2, 'sana', 'Sana Tariq');

INSERT INTO user_profiles (user_id, bio, avatar_color) VALUES
(1, 'Sci-fi & world cinema enthusiast tracking favorites and actor links.', '#2563eb'),
(2, 'Exploring cozy animation, mysteries, and South Asian indies.', '#059669');

INSERT INTO user_preferences (user_id, default_min_rating, default_max_runtime, recent_history_limit) VALUES
(1, 7.5, 160, 20),
(2, NULL, NULL, 20);

INSERT INTO user_preferred_genres (user_id, genre_id) VALUES
(1, 2), (1, 6), (2, 8), (2, 1);

INSERT INTO user_preferred_moods (user_id, mood_id) VALUES
(1, 1), (1, 3), (2, 4), (2, 2);

INSERT INTO user_movie_records (user_id, movie_id, is_watched, is_favorite, personal_rating) VALUES
(1, 1, 1, 1, 9),
(1, 14, 1, 1, 10),
(1, 6, 1, 0, 8);

INSERT INTO watchlist_order (user_id, movie_id, position) VALUES
(1, 2, 0),
(1, 35, 1),
(1, 18, 2);

INSERT INTO next_up_order (user_id, movie_id, position) VALUES
(1, 30, 0),
(1, 46, 1);

INSERT INTO recent_history (user_id, movie_id, position, viewed_at) VALUES
(1, 14, 0, '2026-12-01 18:00:00'),
(1, 1, 1, '2026-12-01 17:30:00');
