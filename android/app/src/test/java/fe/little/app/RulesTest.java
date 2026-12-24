package fe.little.app;

import static org.junit.Assert.assertEquals;
import java.time.*;
import org.junit.Test;

public class RulesTest {
    @Test public void stepsAddUp() {
        assertEquals(0, Steps.add(500, false, 1000, 9000));    // 新的一天从 0 开始
        assertEquals(700, Steps.add(500, true, 1000, 1200));
        assertEquals(500, Steps.add(500, true, 1200, 1200));   // 重复读不增加
        assertEquals(530, Steps.add(500, true, 1200, 30));     // 手机重启过
    }
    @Test public void alarmIsAlwaysAhead() {
        LocalDateTime n = LocalDateTime.of(2026, 12, 31, 19, 0);
        assertEquals(LocalDateTime.of(2027, 1, 1, 19, 0), Alarms.next(n, LocalTime.of(19, 0)));
        assertEquals(LocalDateTime.of(2026, 12, 31, 21, 0), Alarms.next(n, LocalTime.of(21, 0)));
        assertEquals(LocalDateTime.of(2027, 1, 1, 0, 1), Alarms.next(n, LocalTime.of(0, 1)));
    }
}
