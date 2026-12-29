/**
 * @file crc.cpp
 * @brief CRC-8/DVB-S2 implementation used by the CRSF parser.
 *
 * The look-up table is generated using the standard bit-reflection-free
 * method for polynomial 0xD5.  Every entry is computed once at program
 * start (static initialisation) so the per-byte cost at runtime is a
 * single table look-up and XOR.
 *
 * @project OpenCRSF
 * @license MIT
 */

#include "crc.h"

// ============================================================
//  Look-up table — generated for polynomial 0xD5 (DVB-S2)
// ============================================================

/**
 * @brief Generate one entry of the CRC-8/DVB-S2 look-up table.
 *
 * This helper is used only during static initialisation; the compiler
 * will constant-fold it entirely when optimisation is enabled.
 *
 * @param index Byte value (0–255) for which to compute the CRC remainder.
 * @return uint8_t The CRC-8 remainder for that byte.
 */
static constexpr uint8_t crc8_entry(uint8_t index)
{
    constexpr uint8_t POLY = 0xD5;
    uint8_t crc = index;
    for (uint8_t bit = 0; bit < 8; ++bit) {
        if (crc & 0x80u) {
            crc = static_cast<uint8_t>((crc << 1u) ^ POLY);
        } else {
            crc = static_cast<uint8_t>(crc << 1u);
        }
    }
    return crc;
}

// The table is defined here (one translation unit) and declared extern in the header.
const uint8_t CRC8_DVBS2::TABLE[256] = {
    crc8_entry(0),   crc8_entry(1),   crc8_entry(2),   crc8_entry(3),
    crc8_entry(4),   crc8_entry(5),   crc8_entry(6),   crc8_entry(7),
    crc8_entry(8),   crc8_entry(9),   crc8_entry(10),  crc8_entry(11),
    crc8_entry(12),  crc8_entry(13),  crc8_entry(14),  crc8_entry(15),
    crc8_entry(16),  crc8_entry(17),  crc8_entry(18),  crc8_entry(19),
    crc8_entry(20),  crc8_entry(21),  crc8_entry(22),  crc8_entry(23),
    crc8_entry(24),  crc8_entry(25),  crc8_entry(26),  crc8_entry(27),
    crc8_entry(28),  crc8_entry(29),  crc8_entry(30),  crc8_entry(31),
    crc8_entry(32),  crc8_entry(33),  crc8_entry(34),  crc8_entry(35),
    crc8_entry(36),  crc8_entry(37),  crc8_entry(38),  crc8_entry(39),
    crc8_entry(40),  crc8_entry(41),  crc8_entry(42),  crc8_entry(43),
    crc8_entry(44),  crc8_entry(45),  crc8_entry(46),  crc8_entry(47),
    crc8_entry(48),  crc8_entry(49),  crc8_entry(50),  crc8_entry(51),
    crc8_entry(52),  crc8_entry(53),  crc8_entry(54),  crc8_entry(55),
    crc8_entry(56),  crc8_entry(57),  crc8_entry(58),  crc8_entry(59),
    crc8_entry(60),  crc8_entry(61),  crc8_entry(62),  crc8_entry(63),
    crc8_entry(64),  crc8_entry(65),  crc8_entry(66),  crc8_entry(67),
    crc8_entry(68),  crc8_entry(69),  crc8_entry(70),  crc8_entry(71),
    crc8_entry(72),  crc8_entry(73),  crc8_entry(74),  crc8_entry(75),
    crc8_entry(76),  crc8_entry(77),  crc8_entry(78),  crc8_entry(79),
    crc8_entry(80),  crc8_entry(81),  crc8_entry(82),  crc8_entry(83),
    crc8_entry(84),  crc8_entry(85),  crc8_entry(86),  crc8_entry(87),
    crc8_entry(88),  crc8_entry(89),  crc8_entry(90),  crc8_entry(91),
    crc8_entry(92),  crc8_entry(93),  crc8_entry(94),  crc8_entry(95),
    crc8_entry(96),  crc8_entry(97),  crc8_entry(98),  crc8_entry(99),
    crc8_entry(100), crc8_entry(101), crc8_entry(102), crc8_entry(103),
    crc8_entry(104), crc8_entry(105), crc8_entry(106), crc8_entry(107),
    crc8_entry(108), crc8_entry(109), crc8_entry(110), crc8_entry(111),
    crc8_entry(112), crc8_entry(113), crc8_entry(114), crc8_entry(115),
    crc8_entry(116), crc8_entry(117), crc8_entry(118), crc8_entry(119),
    crc8_entry(120), crc8_entry(121), crc8_entry(122), crc8_entry(123),
    crc8_entry(124), crc8_entry(125), crc8_entry(126), crc8_entry(127),
    crc8_entry(128), crc8_entry(129), crc8_entry(130), crc8_entry(131),
    crc8_entry(132), crc8_entry(133), crc8_entry(134), crc8_entry(135),
    crc8_entry(136), crc8_entry(137), crc8_entry(138), crc8_entry(139),
    crc8_entry(140), crc8_entry(141), crc8_entry(142), crc8_entry(143),
    crc8_entry(144), crc8_entry(145), crc8_entry(146), crc8_entry(147),
    crc8_entry(148), crc8_entry(149), crc8_entry(150), crc8_entry(151),
    crc8_entry(152), crc8_entry(153), crc8_entry(154), crc8_entry(155),
    crc8_entry(156), crc8_entry(157), crc8_entry(158), crc8_entry(159),
    crc8_entry(160), crc8_entry(161), crc8_entry(162), crc8_entry(163),
    crc8_entry(164), crc8_entry(165), crc8_entry(166), crc8_entry(167),
    crc8_entry(168), crc8_entry(169), crc8_entry(170), crc8_entry(171),
    crc8_entry(172), crc8_entry(173), crc8_entry(174), crc8_entry(175),
    crc8_entry(176), crc8_entry(177), crc8_entry(178), crc8_entry(179),
    crc8_entry(180), crc8_entry(181), crc8_entry(182), crc8_entry(183),
    crc8_entry(184), crc8_entry(185), crc8_entry(186), crc8_entry(187),
    crc8_entry(188), crc8_entry(189), crc8_entry(190), crc8_entry(191),
    crc8_entry(192), crc8_entry(193), crc8_entry(194), crc8_entry(195),
    crc8_entry(196), crc8_entry(197), crc8_entry(198), crc8_entry(199),
    crc8_entry(200), crc8_entry(201), crc8_entry(202), crc8_entry(203),
    crc8_entry(204), crc8_entry(205), crc8_entry(206), crc8_entry(207),
    crc8_entry(208), crc8_entry(209), crc8_entry(210), crc8_entry(211),
    crc8_entry(212), crc8_entry(213), crc8_entry(214), crc8_entry(215),
    crc8_entry(216), crc8_entry(217), crc8_entry(218), crc8_entry(219),
    crc8_entry(220), crc8_entry(221), crc8_entry(222), crc8_entry(223),
    crc8_entry(224), crc8_entry(225), crc8_entry(226), crc8_entry(227),
    crc8_entry(228), crc8_entry(229), crc8_entry(230), crc8_entry(231),
    crc8_entry(232), crc8_entry(233), crc8_entry(234), crc8_entry(235),
    crc8_entry(236), crc8_entry(237), crc8_entry(238), crc8_entry(239),
    crc8_entry(240), crc8_entry(241), crc8_entry(242), crc8_entry(243),
    crc8_entry(244), crc8_entry(245), crc8_entry(246), crc8_entry(247),
    crc8_entry(248), crc8_entry(249), crc8_entry(250), crc8_entry(251),
    crc8_entry(252), crc8_entry(253), crc8_entry(254), crc8_entry(255)
};

// ============================================================
//  Public API
// ============================================================

uint8_t CRC8_DVBS2::update(uint8_t crc, uint8_t byte)
{
    return TABLE[crc ^ byte];
}

uint8_t CRC8_DVBS2::compute(const uint8_t* data, size_t length)
{
    uint8_t crc = 0x00;
    for (size_t i = 0; i < length; ++i) {
        crc = update(crc, data[i]);
    }
    return crc;
}
