USE university_large;

CREATE TABLE IF NOT EXISTS teaching_quota (
    ID VARCHAR(5) NOT NULL,
    max_sections INT NOT NULL DEFAULT 3,
    max_credits INT NOT NULL DEFAULT 9,
    note VARCHAR(255) DEFAULT NULL,
    PRIMARY KEY (ID),
    CONSTRAINT fk_quota_instructor
        FOREIGN KEY (ID) REFERENCES instructor(ID)
        ON DELETE CASCADE ON UPDATE CASCADE,
    CONSTRAINT chk_max_sections CHECK (max_sections >= 1),
    CONSTRAINT chk_max_credits CHECK (max_credits >= 1)
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4 COLLATE=utf8mb4_unicode_ci;
